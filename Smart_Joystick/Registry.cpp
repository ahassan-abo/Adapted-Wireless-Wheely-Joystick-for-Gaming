#include "Registry.h"
#include <cstring>

// Die Bluetooth-Adresse ordnet jedem angemeldeten Puck seinen Platz zu.
Registry::Registry() = default;
int Registry::find(const DeviceId& id) const {
  for (int i = 0; i < kMax; ++i) {
    if (used_[i] && ids_[i].type == id.type &&
        std::memcmp(ids_[i].address, id.address, sizeof(id.address)) == 0) {
      return i;
    }
  }
  return -1;
}
int Registry::freeSlot() const {
  for (int i = 0; i < kMax; ++i) {
    if (!used_[i]) {
      return i;
    }
  }
  return -1;
}
bool Registry::set(int slot, const DeviceId& id) {
  if (slot < 0 || slot >= kMax || (find(id) >= 0 && find(id) != slot)) {
    return false;
  }
  ids_[slot] = id;
  used_[slot] = true;
  return true;
}
bool Registry::valid(int slot) const {
  return slot >= 0 && slot < kMax && used_[slot];
}
DeviceId Registry::get(int slot) const {
  return valid(slot) ? ids_[slot] : DeviceId{};
}
void Registry::clear() {
  for (int i = 0; i < kMax; ++i) {
    used_[i] = false;
    ids_[i] = DeviceId{};
  }
}
