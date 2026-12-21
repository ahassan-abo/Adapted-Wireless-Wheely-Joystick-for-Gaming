#pragma once
#include <stdint.h>
#include "Tasten.h"

// Verbindung und Anmeldung der beiden Puck-Taster.
namespace MultiPuck {
void begin();
void poll();
void startPairing();
bool pairing();
}
// Meldet ein erkanntes Tastmuster an das Hauptprogramm.
void onPuckPattern(uint8_t slot, Pattern pattern);
