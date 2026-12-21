#pragma once

#include <stdint.h>

// Ein Puck kann kurz, kurz-kurz, kurz-lang oder lang gedrückt werden.
enum class Pattern : uint8_t { None, Single, Double, ShortLong, Long };

class ButtonPatterns {
 public:
  // Zeiten in Millisekunden: lang ab 600 ms, Pause zwischen zwei Drücken 500 ms.
  static constexpr uint32_t kLongMs = 600;
  static constexpr uint32_t kGapMs = 500;
  Pattern edge(bool down, uint32_t now);
  Pattern tick(uint32_t now);
  void reset();

 private:
  bool down_ = false;
  bool pending_ = false;
  bool second_ = false;
  uint32_t downAt_ = 0;
  uint32_t releasedAt_ = 0;
};

// Der Joystick-Taster schaltet zwischen Maus und WASD um.
enum class ModeSignal : uint8_t { None, Toggle };
class ModeButton {
 public:
  ModeSignal update(bool pressed, uint32_t now);

 private:
  bool initialized_ = false, raw_ = false, stable_ = false, armed_ = false;
  uint32_t changedAt_ = 0;
};

// Bewegung nach links und rechts
struct HorizontalKeys {
  bool left;
  bool right;
};
HorizontalKeys horizontalKeys(int x, bool leftWasDown, bool rightWasDown);

// Eine Aktion ist ein Mausklick, eine Tastaturtaste oder keine Funktion.
enum class ActionType : uint8_t { None = 0, Left = 1, Right = 2, Middle = 3, Key = 4 };
struct Action {
  ActionType type;
  uint8_t key;
  uint8_t modifiers;
  Action(ActionType t = ActionType::None, uint8_t k = 0, uint8_t m = 0)
      : type(t), key(k), modifiers(m) {
  }
};

class Bindings {
 public:
  // Zwei Pucks mit je vier Druckmustern.
  static constexpr int kSlots = 2;
  static constexpr int kPatterns = 4;
  Bindings();
  void defaults();
  bool set(int slot, int pattern, Action action);
  Action get(int slot, int pattern) const;
  static int patternIndex(Pattern pattern);

 private:
  Action table_[kSlots][kPatterns]{};
};
