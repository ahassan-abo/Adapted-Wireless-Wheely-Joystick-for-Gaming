#include "MultiPuck.h"
#include "Registry.h"
#include <bluefruit.h>
#include <InternalFileSystem.h>
#include <stddef.h>
#include <string.h>
#include <atomic>

using namespace Adafruit_LittleFS_Namespace;
namespace {
constexpr uint32_t PAIR_MS = 60000, CANDIDATE_MS = 20000, DISCOVERY_MS = 500,
                   CONNECT_TIMEOUT_MS = 10000;
constexpr uint32_t STORE_MAGIC = 0x504b3031;
const char* STORE_PATH = "/pucks1.dat";
const char* TEMP_PATH = "/pucks1.tmp";
// Dieselben Bluetooth-Kennungen stehen im Puck-Programm.
const uint8_t serviceUuid[] = {0xee, 0x86, 0x7d, 0x8e, 0x90, 0xa4, 0x4f, 0x0a,
                               0x00, 0x0b, 0x00, 0x00, 0x0f, 0xf8, 0x71, 0xdf};
const uint8_t charUuid[] = {0xee, 0x86, 0x7d, 0x8e, 0x90, 0xa4, 0x4f, 0x0a,
                            0x00, 0x0b, 0x01, 0x00, 0x0f, 0xf8, 0x71, 0xdf};

// Jeder Platz enthält die Verbindung und die Tastmuster eines Pucks.
struct Slot {
  BLEClientService service;
  BLEClientCharacteristic characteristic;
  std::atomic<uint16_t> handle{BLE_CONN_HANDLE_INVALID};
  DeviceId id{};
  std::atomic<bool> candidate{false}, discovery{false}, disconnected{false};
  bool armed = false;
  uint32_t connectedAt = 0;
  ButtonPatterns patterns;
  Slot() : service(serviceUuid), characteristic(charUuid) {
  }
};
Slot slots[Registry::kMax];
Registry registry;
bool fsReady = false;
std::atomic<bool> connecting{false};
std::atomic<uint32_t> connectStarted{0};
std::atomic<bool> pairOpen{false};
std::atomic<uint32_t> pairStart{0};

// Bluetooth-Ereignisse werden gesammelt und in loop() nacheinander verarbeitet.
struct PuckEvent {
  uint8_t slot, state;
  uint16_t handle;
  uint32_t at;
};
QueueHandle_t events = nullptr;
std::atomic<bool> overflow{false};

// Die Sperre schützt die Zuordnung vor gleichzeitigen Änderungen.
int registryFind(const DeviceId& id) {
  taskENTER_CRITICAL();
  const int result = registry.find(id);
  taskEXIT_CRITICAL();
  return result;
}
int registryFreeSlot() {
  taskENTER_CRITICAL();
  const int result = registry.freeSlot();
  taskEXIT_CRITICAL();
  return result;
}
bool registryValid(int slot) {
  taskENTER_CRITICAL();
  const bool result = registry.valid(slot);
  taskEXIT_CRITICAL();
  return result;
}

// Prüfwert und Zwischendatei schützen die gespeicherte Puck-Liste.
struct Store {
  uint32_t magic;
  uint8_t used[Registry::kMax];
  DeviceId ids[Registry::kMax];
  uint32_t checksum;
};
uint32_t checksum(const Store& data) {
  uint32_t result = 2166136261u;
  const uint8_t* bytes = reinterpret_cast<const uint8_t*>(&data);
  for (size_t i = 0; i < offsetof(Store, checksum); ++i) {
    result = (result ^ bytes[i]) * 16777619u;
  }
  return result;
}
bool saveRegistry() {
  if (!fsReady) {
    return false;
  }
  Store data{};
  data.magic = STORE_MAGIC;
  taskENTER_CRITICAL();
  for (int i = 0; i < Registry::kMax; ++i) {
    data.used[i] = registry.valid(i) ? 1 : 0;
    if (data.used[i]) {
      data.ids[i] = registry.get(i);
    }
  }
  taskEXIT_CRITICAL();
  data.checksum = checksum(data);
  InternalFS.remove(TEMP_PATH);
  File file(InternalFS);
  if (!file.open(TEMP_PATH, FILE_O_WRITE)) {
    return false;
  }
  const bool written =
      file.write(reinterpret_cast<const uint8_t*>(&data), sizeof(data)) == sizeof(data);
  file.close();
  if (!written || !InternalFS.rename(TEMP_PATH, STORE_PATH)) {
    InternalFS.remove(TEMP_PATH);
    return false;
  }
  return true;
}
void loadRegistry() {
  if (!fsReady) {
    return;
  }
  File file(InternalFS);
  if (!file.open(STORE_PATH, FILE_O_READ)) {
    return;
  }
  Store data{};
  const bool ok = file.read(reinterpret_cast<uint8_t*>(&data), sizeof(data)) == sizeof(data);
  file.close();
  if (!ok || data.magic != STORE_MAGIC || data.checksum != checksum(data)) {
    Serial.println("[PUCK] Gespeicherte Liste ungültig; Pucks neu anmelden.");
    return;
  }
  for (int i = 0; i < Registry::kMax; ++i) {
    if (data.used[i] && !registry.set(i, data.ids[i])) {
      registry.clear();
      Serial.println("[PUCK] Gespeicherte Adressen ungültig.");
      return;
    }
  }
}
DeviceId deviceId(const ble_gap_addr_t& addr) {
  DeviceId id{};
  id.type = addr.addr_type;
  memcpy(id.address, addr.addr, 6);
  return id;
}
bool windowOpen() {
  return pairOpen && uint32_t(millis() - pairStart) < PAIR_MS;
}
bool canScan() {
  if (connecting) {
    return false;
  }
  for (int i = 0; i < Registry::kMax; ++i) {
    if (slots[i].discovery || slots[i].candidate) {
      return false;
    }
  }
  for (int i = 0; i < Registry::kMax; ++i) {
    if (registryValid(i) && slots[i].handle == BLE_CONN_HANDLE_INVALID) {
      return true;
    }
  }
  return windowOpen() && registryFreeSlot() >= 0;
}
void startScanIfNeeded() {
  if (canScan() && !Bluefruit.Scanner.isRunning()) {
    Bluefruit.Scanner.start(0);
  }
}
bool looksLikePuck(ble_gap_evt_adv_report_t* report) {
  uint8_t name[32]{};
  uint8_t n = Bluefruit.Scanner.parseReportByType(report, BLE_GAP_AD_TYPE_COMPLETE_LOCAL_NAME, name,
                                                  sizeof(name));
  if (!n) {
    n = Bluefruit.Scanner.parseReportByType(report, BLE_GAP_AD_TYPE_SHORT_LOCAL_NAME, name,
                                            sizeof(name));
  }
  return n >= 7 && memcmp(name, "Puck.js", 7) == 0;
}
// Bekannte Pucks wiederfinden; neue nur während der Anmeldung annehmen.
void scanCallback(ble_gap_evt_adv_report_t* report) {
  const DeviceId id = deviceId(report->peer_addr);
  const int known = registryFind(id);
  const bool knownFree = known >= 0 && slots[known].handle == BLE_CONN_HANDLE_INVALID;
  const bool candidate =
      known < 0 && windowOpen() && registryFreeSlot() >= 0 && looksLikePuck(report);
  if (!connecting && (knownFree || candidate)) {
    const bool stopped = Bluefruit.Scanner.stop();
    connecting = true;
    connectStarted = millis();
    if (Bluefruit.Central.connect(report)) {
      return;
    }
    connecting = false;
    if (stopped) {
      Bluefruit.Scanner.start(0);
    } else {
      Bluefruit.Scanner.resume();
    }
    return;
  }
  Bluefruit.Scanner.resume();
}
// Der Puck sendet 0 für gedrückt und 1 für losgelassen.
void notifyCallback(BLEClientCharacteristic* chr, uint8_t* data, uint16_t len) {
  if (len != 1 || data[0] > 1 || !events) {
    return;
  }
  for (int i = 0; i < Registry::kMax; ++i) {
    if (chr == &slots[i].characteristic) {
      PuckEvent event{uint8_t(i), data[0], chr->connHandle(), millis()};
      if (xQueueSend(events, &event, 0) != pdTRUE) {
        overflow = true;
      }
      return;
    }
  }
}
void connectCallback(uint16_t handle) {
  BLEConnection* conn = Bluefruit.Connection(handle);
  if (!conn) {
    connecting = false;
    return;
  }
  DeviceId id = deviceId(conn->getPeerAddr());
  int slot = registryFind(id);
  bool candidate = slot < 0;
  if (candidate && windowOpen()) {
    slot = registryFreeSlot();
  }
  if (slot < 0 || slots[slot].handle != BLE_CONN_HANDLE_INVALID) {
    connecting = false;
    Bluefruit.disconnect(handle);
    return;
  }
  Slot& s = slots[slot];
  s.id = id;
  s.candidate = candidate;
  s.armed = false;
  s.connectedAt = millis();
  s.patterns.reset();
  s.disconnected = false;
  s.discovery = true;
  s.handle = handle;
  connecting = false;
  conn->requestConnectionParameter(80, 160);
  Serial.printf("[PUCK] Puck %d verbunden; Verbindung wird geprüft.\n", slot + 1);
}
void disconnectCallback(uint16_t handle, uint8_t reason) {
  connecting = false;
  for (int i = 0; i < Registry::kMax; ++i) {
    if (slots[i].handle == handle) {
      slots[i].disconnected = true;
      Serial.printf("[PUCK] Puck %d getrennt (%u).\n", i + 1, reason);
      break;
    }
  }
}
// Bei einem neuen Puck bestätigt der erste Tastendruck nur die Anmeldung.
void acceptEvent(const PuckEvent& event) {
  if (event.slot >= Registry::kMax) {
    return;
  }
  Slot& s = slots[event.slot];
  if (event.handle != s.handle || s.discovery) {
    return;
  }
  if (!s.armed) {
    if (event.state == 1) {
      s.armed = true;
    }
    return;
  }
  if (s.candidate) {
    if (event.state != 0 || !windowOpen()) {
      return;
    }
    taskENTER_CRITICAL();
    Registry old = registry;
    const bool assigned = registry.set(event.slot, s.id);
    taskEXIT_CRITICAL();
    if (!assigned || !saveRegistry()) {
      taskENTER_CRITICAL();
      registry = old;
      taskEXIT_CRITICAL();
      Serial.println("[PUCK] Anmeldung konnte nicht gespeichert werden.");
      Bluefruit.disconnect(s.handle);
      return;
    }
    s.candidate = false;
    s.armed = false;
    s.patterns.reset();
    Serial.printf("[PUCK] Puck %u angemeldet. Bitte Taste loslassen.\n", unsigned(event.slot) + 1);
    if (registryFreeSlot() < 0) {
      pairOpen = false;
    }
    return;
  }
  Pattern result = s.patterns.edge(event.state == 0, event.at);
  if (result != Pattern::None) {
    onPuckPattern(event.slot, result);
  }
}
}

void MultiPuck::begin() {
  // Gespeicherte Pucks laden und Bluetooth-Suche vorbereiten.
  fsReady = InternalFS.begin();
  if (!fsReady) {
    Serial.println("[PUCK] Speicher nicht verfügbar; Anmeldung kann nicht gespeichert werden.");
  }
  loadRegistry();
  events = xQueueCreate(32, sizeof(PuckEvent));
  if (!events) {
    Serial.println("[PUCK] Speicher für Tastendrücke konnte nicht angelegt werden.");
  }
  for (int i = 0; i < Registry::kMax; ++i) {
    slots[i].service.begin();
    slots[i].characteristic.begin(&slots[i].service);
    slots[i].characteristic.setNotifyCallback(notifyCallback);
  }
  Bluefruit.Central.setConnectCallback(connectCallback);
  Bluefruit.Central.setDisconnectCallback(disconnectCallback);
  Bluefruit.Scanner.setRxCallback(scanCallback);
  Bluefruit.Scanner.useActiveScan(true);
  Bluefruit.Scanner.setInterval(160, 80);
  // Nach dem Einschalten neue Pucks zulassen, solange ein Platz frei ist.
  if (registryFreeSlot() >= 0) {
    startPairing();
  }
  startScanIfNeeded();
}
void MultiPuck::startPairing() {
  // Neue Pucks können 60 Sekunden lang angemeldet werden.
  if (!fsReady || !events || registryFreeSlot() < 0) {
    Serial.println("[PUCK] Anmeldung nicht möglich: Speicherproblem oder kein Platz frei.");
    return;
  }
  pairOpen = true;
  pairStart = millis();
  Serial.println("[PUCK] Anmeldung 60 Sekunden offen. Gewünschten Puck drücken.");
  startScanIfNeeded();
}
bool MultiPuck::pairing() {
  return windowOpen();
}
void MultiPuck::poll() {
  // Verbindungen und eingegangene Tastendrücke regelmäßig bearbeiten.
  for (int i = 0; i < Registry::kMax; ++i) {
    if (slots[i].disconnected.exchange(false)) {
      slots[i].handle = BLE_CONN_HANDLE_INVALID;
      slots[i].candidate = false;
      slots[i].discovery = false;
      slots[i].armed = false;
      slots[i].patterns.reset();
    }
  }
  if (connecting && uint32_t(millis() - connectStarted) >= CONNECT_TIMEOUT_MS) {
    sd_ble_gap_connect_cancel();
    connecting = false;
    if (Bluefruit.Scanner.isRunning()) {
      Bluefruit.Scanner.resume();
    } else {
      startScanIfNeeded();
    }
    Serial.println("[PUCK] Verbindung dauerte zu lange; neue Suche.");
  }
  if (pairOpen && !windowOpen()) {
    pairOpen = false;
    if (!canScan() && Bluefruit.Scanner.isRunning()) {
      Bluefruit.Scanner.stop();
    }
  }
  for (int i = 0; i < Registry::kMax; ++i) {
    Slot& s = slots[i];
    if (s.handle == BLE_CONN_HANDLE_INVALID) {
      continue;
    }
    if (s.discovery && uint32_t(millis() - s.connectedAt) >= DISCOVERY_MS) {
      s.discovery = false;
      bool ok = s.service.discover(s.handle) && s.characteristic.discover() &&
                s.characteristic.enableNotify();
      if (!ok) {
        Serial.println("[PUCK] Verbindung zum Taster konnte nicht eingerichtet werden.");
        Bluefruit.disconnect(s.handle);
        continue;
      }
      // Dieser Leseweg wartet länger auf die Antwort des Pucks.
      uint8_t initial = 0xff;
      const ble_gattc_handle_range_t range = s.service.getHandleRange();
      const uint16_t length = Bluefruit.Gatt.readCharByUuid(
          s.handle, s.characteristic.uuid, &initial, 1, range.start_handle, range.end_handle);
      // Wenn der Anfangswert fehlt, erst nach einem Loslassen aktivieren.
      s.armed = (length == 1 && initial == 1);
      if (!length) {
        Serial.println("[PUCK] Bitte Taste einmal drücken und loslassen.");
      }
      Serial.printf("[PUCK] Puck %d bereit%s.\n", i + 1,
                    s.candidate ? "; zum Anmelden drücken" : "");
    }
    if (s.candidate && (uint32_t(millis() - s.connectedAt) >= CANDIDATE_MS || !windowOpen())) {
      Serial.println("[PUCK] Anmeldung nicht rechtzeitig bestätigt.");
      Bluefruit.disconnect(s.handle);
    }
  }
  if (overflow.exchange(false)) {
    for (int i = 0; i < Registry::kMax; ++i) {
      slots[i].patterns.reset();
      slots[i].armed = false;
    }
    if (events) {
      xQueueReset(events);
    }
    Serial.println("[PUCK] Zu viele Tastendrücke; bitte loslassen und erneut drücken.");
  }
  PuckEvent event{};
  while (events && xQueueReceive(events, &event, 0) == pdTRUE) {
    acceptEvent(event);
  }
  const uint32_t now = millis();
  for (int i = 0; i < Registry::kMax; ++i) {
    if (slots[i].handle != BLE_CONN_HANDLE_INVALID && !slots[i].candidate && slots[i].armed) {
      Pattern result = slots[i].patterns.tick(now);
      if (result != Pattern::None) {
        onPuckPattern(uint8_t(i), result);
      }
    }
  }
  startScanIfNeeded();
}
