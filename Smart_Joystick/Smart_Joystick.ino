/*
 * Smart Joystick
 * Die Bewegungssteuerung baut auf „Adapted Wireless Wheely Joystick for Gaming“
 * auf.
 * Der XIAO verbindet sich mit dem Computer und bis zu zwei Puck-Tastern.
 */
#include <bluefruit.h>
#include <LSM6DS3.h>
#include <Wire.h>
#include <atomic>
#include "MultiPuck.h"
#include "Tasten.h"
#include "Einstellungen.h"

// Der zusätzliche Taster verbindet D2 mit GND. D2 muss im Aufbau frei sein.
#define MODE_BUTTON_PIN D2
constexpr uint32_t ACTION_PULSE_MS = 80;

uint8_t const desc_hid_report[] = {TUD_HID_REPORT_DESC_MOUSE(HID_REPORT_ID(1)),
                                   TUD_HID_REPORT_DESC_KEYBOARD(HID_REPORT_ID(2))};
BLEHidGeneric blehid(2, 0, 0);
LSM6DS3 imu(I2C_MODE, 0x6A);
int mode = 1;  // 0 = Maus, 1 = WASD
volatile uint16_t pcConnHandle = BLE_CONN_HANDLE_INVALID;
std::atomic<bool> pcDisconnectPending{false};
bool isUpPressed = false, isDownPressed = false, isLeftPressed = false, isRightPressed = false;
uint8_t extraKey = 0, extraModifiers = 0, mouseButtons = 0;
Bindings bindings;
void configReply(const char* line, void*) {
  Serial.println(line);
}
ConfigProtocol config(bindings, configReply);

// Bewegungen und Tastendrücke an den verbundenen Computer senden.
void sendMouse(int8_t x, int8_t y) {
  if (pcConnHandle == BLE_CONN_HANDLE_INVALID) {
    return;
  }
  hid_mouse_report_t r = {0};
  r.buttons = mouseButtons;
  r.x = x;
  r.y = y;
  blehid.inputReport(1, &r, sizeof(r));
}
void sendKeyboard() {
  if (pcConnHandle == BLE_CONN_HANDLE_INVALID) {
    return;
  }
  hid_keyboard_report_t r = {0};
  int idx = 0;
  r.modifier = extraModifiers;
  if (isUpPressed) {
    r.keycode[idx++] = HID_KEY_W;
  }
  if (isDownPressed) {
    r.keycode[idx++] = HID_KEY_S;
  }
  if (isLeftPressed) {
    r.keycode[idx++] = HID_KEY_A;
  }
  if (isRightPressed) {
    r.keycode[idx++] = HID_KEY_D;
  }
  bool alreadyDown = false;
  for (int i = 0; i < idx; ++i) {
    if (r.keycode[i] == extraKey) {
      alreadyDown = true;
    }
  }
  if (extraKey && !alreadyDown && idx < 6) {
    r.keycode[idx++] = extraKey;
  }
  blehid.inputReport(2, &r, sizeof(r));
}
void toggleMode() {
  if (mode == 1) {
    // Vor dem Wechsel alle gehaltenen WASD-Tasten loslassen.
    isUpPressed = isDownPressed = isLeftPressed = isRightPressed = false;
    sendKeyboard();
  }
  mode = (mode == 1) ? 0 : 1;
  Serial.printf("[MODUS] %s\n", mode == 0 ? "Maus" : "WASD");
}

// Aktionen werden nacheinander kurz gedrückt und wieder losgelassen.
Action actions[8]{};
uint8_t actionHead = 0, actionTail = 0;
Action currentAction{};
uint32_t actionStarted = 0;
void enqueue(Action action) {
  if (action.type == ActionType::None) {
    return;
  }
  uint8_t next = (actionHead + 1) % 8;
  if (next == actionTail) {
    Serial.println("[TASTEN] Zu viele Aktionen gleichzeitig; Eingabe übersprungen.");
    return;
  }
  actions[actionHead] = action;
  actionHead = next;
}
void onPuckPattern(uint8_t slot, Pattern p) {
  int pattern = Bindings::patternIndex(p);
  if (slot < Bindings::kSlots && pattern >= 0) {
    enqueue(bindings.get(slot, pattern));
  }
}
void clearActions() {
  actionHead = actionTail = 0;
  currentAction = Action{};
  extraKey = extraModifiers = mouseButtons = 0;
}
void runActions(uint32_t now) {
  if (currentAction.type != ActionType::None && uint32_t(now - actionStarted) >= ACTION_PULSE_MS) {
    if (currentAction.type == ActionType::Key) {
      extraKey = extraModifiers = 0;
      sendKeyboard();
    } else {
      mouseButtons = 0;
      sendMouse(0, 0);
    }
    currentAction = Action{};
  }
  if (currentAction.type != ActionType::None || actionTail == actionHead) {
    return;
  }
  Action next = actions[actionTail];
  actionTail = (actionTail + 1) % 8;
  if (pcConnHandle == BLE_CONN_HANDLE_INVALID) {
    return;
  }
  currentAction = next;
  actionStarted = now;
  if (next.type == ActionType::Key) {
    extraKey = next.key;
    extraModifiers = next.modifiers;
    sendKeyboard();
  } else {
    mouseButtons = (next.type == ActionType::Left) ? 1 : (next.type == ActionType::Right ? 2 : 4);
    sendMouse(0, 0);
  }
}
// Nachrichten vom Einstellungsprogramm über USB empfangen.
void pollConfigSerial() {
  static char line[128];
  static size_t length = 0;
  static bool overflow = false;
  int budget = 64;
  while (budget-- > 0 && Serial.available()) {
    const int c = Serial.read();
    if (c == '\r') {
      continue;
    }
    if (c == '\n') {
      if (overflow) {
        Serial.println("SJ:ERR LONG");
      } else {
        line[length] = '\0';
        config.handle(line);
      }
      length = 0;
      overflow = false;
    } else if (!overflow) {
      if (length + 1 >= sizeof(line)) {
        overflow = true;
      } else {
        line[length++] = char(c);
      }
    }
  }
}
// Nach dem Drücken und Loslassen zwischen Maus und WASD umschalten.
void pollLocalButton(uint32_t now) {
  static ModeButton button;
  if (button.update(digitalRead(MODE_BUTTON_PIN) == LOW, now) == ModeSignal::Toggle) {
    toggleMode();
  }
}
void pcConnected(uint16_t handle) {
  BLEConnection* conn = Bluefruit.Connection(handle);
  if (!conn) {
    return;
  }
  pcConnHandle = handle;
  conn->requestConnectionParameter(6, 12);
  Serial.println("[BLE] Computer verbunden.");
}
void pcDisconnected(uint16_t handle, uint8_t reason) {
  if (handle != pcConnHandle) {
    return;
  }
  pcConnHandle = BLE_CONN_HANDLE_INVALID;
  pcDisconnectPending = true;
  Serial.printf("[BLE] Computer getrennt (%u).\n", reason);
  Bluefruit.Advertising.start(0);
}
void setup() {
  // Taster, Bewegungssensor und Bluetooth beim Start vorbereiten.
  Serial.begin(115200);
  pinMode(MODE_BUTTON_PIN, INPUT_PULLUP);
  pinMode(LED_RED, OUTPUT);
  digitalWrite(LED_RED, HIGH);
  Wire.begin();
  Wire.setClock(400000);
  if (imu.begin() != 0) {
    Serial.println("[FEHLER] Bewegungssensor nicht gefunden.");
    while (1) {
      delay(100);
    }
  }
  if (!Bluefruit.begin(1, 2)) {
    Serial.println("[FEHLER] Bluetooth konnte nicht gestartet werden.");
    while (1) {
      delay(100);
    }
  }
  Bluefruit.autoConnLed(false);
  Bluefruit.setName("XIAO-HID");
  blehid.setReportMap(desc_hid_report, sizeof(desc_hid_report));
  blehid.begin();
  Bluefruit.Periph.setConnectCallback(pcConnected);
  Bluefruit.Periph.setDisconnectCallback(pcDisconnected);
  Bluefruit.Advertising.addFlags(BLE_GAP_ADV_FLAGS_LE_ONLY_GENERAL_DISC_MODE);
  Bluefruit.Advertising.addAppearance(BLE_APPEARANCE_HID_MOUSE);
  Bluefruit.Advertising.addService(blehid);
  Bluefruit.Advertising.addName();
  Bluefruit.Advertising.start(0);
  MultiPuck::begin();
  config.begin();
  Serial.println("[SYSTEM] Bereit. Taster drücken und loslassen: Modus wechseln.");
}
void loop() {
  static uint32_t lastHidMs = 0;
  const uint32_t now = millis();
  if (pcDisconnectPending.exchange(false)) {
    isUpPressed = isDownPressed = isLeftPressed = isRightPressed = false;
    clearActions();
  }
  MultiPuck::poll();
  pollConfigSerial();
  pollLocalButton(now);
  runActions(now);
  digitalWrite(LED_RED, MultiPuck::pairing() && ((now / 250) % 2 == 0) ? LOW : HIGH);
  // Etwa alle 15 ms die Neigung lesen und in Maus- oder WASD-Bewegung umsetzen.
  if (millis() - lastHidMs >= 15) {
    lastHidMs = millis();

    if (pcConnHandle == BLE_CONN_HANDLE_INVALID) {
      return;
    }

    float ax = imu.readFloatAccelX();
    float ay = imu.readFloatAccelY();

    if (mode == 0) {
      // Kleine Bewegungen in der Mitte ignorieren, damit der Mauszeiger ruhig bleibt.
      const float MOUSE_DEADZONE_UP = 0.10f;
      const float MOUSE_DEADZONE_DOWN = 0.45f;

      if (ay > -MOUSE_DEADZONE_UP && ay < MOUSE_DEADZONE_DOWN) {
        ay = 0.0f;
      }

      const float MOUSE_DEADZONE_X = 0.33f;
      if (fabs(ax) < MOUSE_DEADZONE_X) {
        ax = 0.0f;
      }

      int moveX = (int)(ax * 30.0f);
      int moveY = (int)(ay * 30.0f);

      if (moveX != 0 || moveY != 0) {
        int8_t fx = (int8_t)constrain(moveX, -127, 127);
        int8_t fy = (int8_t)constrain(moveY, -127, 127);

        sendMouse(-fx, fy);
      }

    } else {
      int valX = constrain((int)(ax * 127.0f), -127, 127);
      int valY = constrain((int)(ay * 127.0f), -127, 127);

      // Die Loslassgrenzen liegen näher an der Mitte als die Druckgrenzen.
      const int KEY_PRESS_UP = 20;
      const int KEY_PRESS_DOWN = 35;
      const int KEY_RELEASE_UP = 10;
      const int KEY_RELEASE_DOWN = 20;

      bool wantUp = false, wantDown = false, wantLeft = false, wantRight = false;

      if (valY < -KEY_PRESS_UP) {
        wantUp = true;
      } else if (valY > KEY_PRESS_DOWN) {
        wantDown = true;
      }

      if (isUpPressed && valY < -KEY_RELEASE_UP) {
        wantUp = true;
      }
      if (isDownPressed && valY > KEY_RELEASE_DOWN) {
        wantDown = true;
      }

      HorizontalKeys horizontal = horizontalKeys(valX, isLeftPressed, isRightPressed);
      wantLeft = horizontal.left;
      wantRight = horizontal.right;

      if (wantUp != isUpPressed || wantDown != isDownPressed || wantLeft != isLeftPressed ||
          wantRight != isRightPressed) {
        isUpPressed = wantUp;
        isDownPressed = wantDown;
        isLeftPressed = wantLeft;
        isRightPressed = wantRight;

        sendKeyboard();
      }
    }
  }
}
