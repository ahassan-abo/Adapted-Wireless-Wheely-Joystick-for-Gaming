#include "Einstellungen.h"

#include <InternalFileSystem.h>
#include <stddef.h>
#include <cstdio>
#include <cstring>

// Belegung auf dem XIAO speichern.
using namespace Adafruit_LittleFS_Namespace;
namespace {
constexpr uint32_t MAGIC = 0x42494e32u;
const char* PATH = "/bindings2.dat";
const char* TEMP = "/bindings2.tmp";
struct Blob {
  uint32_t magic;
  uint8_t entries[Bindings::kSlots][Bindings::kPatterns][3];
  uint32_t checksum;
};
uint32_t hash(const Blob& blob) {
  uint32_t value = 2166136261u;
  auto bytes = reinterpret_cast<const uint8_t*>(&blob);
  for (size_t i = 0; i < offsetof(Blob, checksum); ++i) {
    value = (value ^ bytes[i]) * 16777619u;
  }
  return value;
}
}
bool BindingsStore::load(Bindings& target) {
  File file(InternalFS);
  if (!file.open(PATH, FILE_O_READ)) {
    return false;
  }
  Blob blob{};
  const bool ok = file.read(reinterpret_cast<uint8_t*>(&blob), sizeof(blob)) == sizeof(blob);
  file.close();
  if (!ok || blob.magic != MAGIC || blob.checksum != hash(blob)) {
    return false;
  }
  Bindings candidate;
  for (int s = 0; s < Bindings::kSlots; ++s) {
    for (int p = 0; p < Bindings::kPatterns; ++p) {
      const uint8_t* e = blob.entries[s][p];
      if (!candidate.set(s, p, Action{static_cast<ActionType>(e[0]), e[1], e[2]})) {
        return false;
      }
    }
  }
  target = candidate;
  return true;
}
bool BindingsStore::save(const Bindings& bindings) {
  Blob blob{};
  blob.magic = MAGIC;
  for (int s = 0; s < Bindings::kSlots; ++s) {
    for (int p = 0; p < Bindings::kPatterns; ++p) {
      const Action a = bindings.get(s, p);
      blob.entries[s][p][0] = static_cast<uint8_t>(a.type);
      blob.entries[s][p][1] = a.key;
      blob.entries[s][p][2] = a.modifiers;
    }
  }
  blob.checksum = hash(blob);
  // Erst die neue Datei schreiben; die alte bleibt bei einem Fehler erhalten.
  InternalFS.remove(TEMP);
  File file(InternalFS);
  if (!file.open(TEMP, FILE_O_WRITE)) {
    return false;
  }
  const bool ok = file.write(reinterpret_cast<const uint8_t*>(&blob), sizeof(blob)) == sizeof(blob);
  file.close();
  if (!ok || !InternalFS.rename(TEMP, PATH)) {
    InternalFS.remove(TEMP);
    return false;
  }
  return true;
}

// Befehle vom Einstellungsskript bearbeiten.
namespace {
// Nur kurze Zahlen annehmen, damit fehlerhafte Eingaben abgelehnt werden.
bool numbers(const char* text, unsigned* values, int count) {
  for (int i = 0; i < count; ++i) {
    while (*text == ' ' || *text == '\t') {
      ++text;
    }
    if (*text < '0' || *text > '9') {
      return false;
    }
    unsigned n = 0;
    do {
      n = n * 10 + unsigned(*text - '0');
      if (n > 255) {
        return false;
      }
      ++text;
    } while (*text >= '0' && *text <= '9');
    values[i] = n;
    if (i < count - 1 && *text != ' ' && *text != '\t') {
      return false;
    }
  }
  while (*text == ' ' || *text == '\t') {
    ++text;
  }
  return *text == '\0';
}
}
ConfigProtocol::ConfigProtocol(Bindings& b, Sender s, void* c) : live_(b), send_(s), context_(c) {
}
void ConfigProtocol::begin() {
  if (!BindingsStore::load(live_)) {
    live_.defaults();
  }
  staged_ = live_;
}
void ConfigProtocol::handle(const char* line) {
  // GET liest die Belegung, SET ändert sie vorläufig, SAVE speichert sie.
  if (std::strcmp(line, "CFG GET") == 0) {
    staged_ = live_;
    send_("SJ:BEGIN 2", context_);
    for (int s = 0; s < Bindings::kSlots; ++s) {
      for (int p = 0; p < Bindings::kPatterns; ++p) {
        const Action a = live_.get(s, p);
        char buf[48];
        std::snprintf(buf, sizeof(buf), "SJ:MAP %d %d %u %u %u", s + 1, p + 1, unsigned(a.type),
                      unsigned(a.key), unsigned(a.modifiers));
        send_(buf, context_);
      }
    }
    send_("SJ:END", context_);
    return;
  }
  if (std::strncmp(line, "CFG SET ", 8) == 0) {
    unsigned v[5]{};
    if (!numbers(line + 8, v, 5) ||
        !staged_.set(int(v[0]) - 1, int(v[1]) - 1,
                     Action{static_cast<ActionType>(v[2]), uint8_t(v[3]), uint8_t(v[4])})) {
      send_("SJ:ERR SET", context_);
    } else {
      send_("SJ:OK SET", context_);
    }
    return;
  }
  if (std::strcmp(line, "CFG SAVE") == 0) {
    if (!BindingsStore::save(staged_)) {
      send_("SJ:ERR SAVE", context_);
      return;
    }
    live_ = staged_;
    send_("SJ:OK SAVE", context_);
    return;
  }
  if (std::strcmp(line, "CFG DEFAULT") == 0) {
    staged_.defaults();
    send_("SJ:OK DEFAULT", context_);
    return;
  }
  send_("SJ:ERR COMMAND", context_);
}
