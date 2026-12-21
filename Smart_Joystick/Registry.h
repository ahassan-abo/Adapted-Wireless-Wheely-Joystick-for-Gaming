#pragma once
#include <stdint.h>

struct DeviceId {
  uint8_t type;
  uint8_t address[6];
};

class Registry {
 public:
  static constexpr int kMax = 2;
  Registry();
  int find(const DeviceId& id) const;
  int freeSlot() const;
  bool set(int slot, const DeviceId& id);
  bool valid(int slot) const;
  DeviceId get(int slot) const;
  void clear();

 private:
  DeviceId ids_[kMax]{};
  bool used_[kMax]{};
};
