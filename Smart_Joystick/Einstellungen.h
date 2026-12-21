#pragma once

#include "Tasten.h"

// Belegung laden, speichern und über USB ändern.
namespace BindingsStore {
bool load(Bindings& target);
bool save(const Bindings& bindings);
}

class ConfigProtocol {
 public:
  using Sender = void (*)(const char*, void*);
  ConfigProtocol(Bindings& live, Sender send, void* context = nullptr);
  void begin();
  void handle(const char* line);

 private:
  Bindings& live_;
  Bindings staged_;
  Sender send_;
  void* context_;
};
