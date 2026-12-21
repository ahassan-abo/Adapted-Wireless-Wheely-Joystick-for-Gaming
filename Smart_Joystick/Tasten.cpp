#include "Tasten.h"

// Tastenmuster der Pucks
Pattern ButtonPatterns::edge(bool down, uint32_t now) {
  // Gleiche Signale hintereinander sind keine neue Betätigung.
  if (down == down_) {
    return Pattern::None;
  }
  down_ = down;
  if (down) {
    downAt_ = now;
    if (pending_ && uint32_t(now - releasedAt_) >= kGapMs) {
      pending_ = false;
      second_ = false;
      return Pattern::Single;
    }
    second_ = pending_;
    return Pattern::None;
  }
  const bool isLong = uint32_t(now - downAt_) >= kLongMs;
  if (second_) {
    pending_ = second_ = false;
    return isLong ? Pattern::ShortLong : Pattern::Double;
  }
  if (isLong) {
    return Pattern::Long;
  }
  pending_ = true;
  releasedAt_ = now;
  return Pattern::None;
}

Pattern ButtonPatterns::tick(uint32_t now) {
  // Erst nach der Wartezeit ist klar, dass kein zweiter Druck folgt.
  if (pending_ && !down_ && uint32_t(now - releasedAt_) >= kGapMs) {
    pending_ = false;
    return Pattern::Single;
  }
  return Pattern::None;
}

void ButtonPatterns::reset() {
  down_ = pending_ = second_ = false;
  downAt_ = releasedAt_ = 0;
}

// Taster am Joystick
ModeSignal ModeButton::update(bool pressed, uint32_t now) {
  if (!initialized_) {
    initialized_ = true;
    raw_ = stable_ = pressed;
    armed_ = !pressed;
    changedAt_ = now;
    return ModeSignal::None;
  }
  if (pressed != raw_) {
    raw_ = pressed;
    changedAt_ = now;
  }
  if (raw_ == stable_ || uint32_t(now - changedAt_) < 35) {
    return ModeSignal::None;
  }
  stable_ = raw_;
  if (stable_) {
    return ModeSignal::None;
  }
  if (!armed_) {
    armed_ = true;
    return ModeSignal::None;
  }
  return ModeSignal::Toggle;
}

// Bewegung nach links und rechts
HorizontalKeys horizontalKeys(int x, bool leftWasDown, bool rightWasDown) {
  // Die Taste wird erst nahe der Mitte losgelassen, damit sie nicht flattert.
  const bool left = x > 30 || (leftWasDown && x > 15);
  const bool right = x < -30 || (rightWasDown && x < -15);
  return {left, right};
}

// Belegung der Puck-Tasten
Bindings::Bindings() {
  defaults();
}
void Bindings::defaults() {
  for (int s = 0; s < kSlots; ++s) {
    for (int p = 0; p < kPatterns; ++p) {
      table_[s][p] = Action{};
    }
  }
  table_[0][0].type = ActionType::Left;
  table_[1][0].type = ActionType::Right;
}
bool Bindings::set(int slot, int pattern, Action action) {
  if (slot < 0 || slot >= kSlots || pattern < 0 || pattern >= kPatterns) {
    return false;
  }
  const uint8_t type = static_cast<uint8_t>(action.type);
  if (type > static_cast<uint8_t>(ActionType::Key)) {
    return false;
  }
  if (pattern == 0) {
    // Der einzelne kurze Druck bleibt für Links- und Rechtsklick reserviert.
    const ActionType fixed = (slot == 0) ? ActionType::Left : ActionType::Right;
    if (action.type != fixed || action.key != 0 || action.modifiers != 0) {
      return false;
    }
  }
  if (action.type == ActionType::Key) {
    if (action.modifiers > 15 || (action.key == 0 && action.modifiers == 0) ||
        (action.key != 0 && (action.key < 4 || action.key > 115))) {
      return false;
    }
  } else if (action.key != 0 || action.modifiers != 0) {
    return false;
  }
  table_[slot][pattern] = action;
  return true;
}
Action Bindings::get(int slot, int pattern) const {
  if (slot < 0 || slot >= kSlots || pattern < 0 || pattern >= kPatterns) {
    return Action{};
  }
  return table_[slot][pattern];
}
int Bindings::patternIndex(Pattern pattern) {
  switch (pattern) {
    case Pattern::Single:
      return 0;
    case Pattern::Double:
      return 1;
    case Pattern::ShortLong:
      return 2;
    case Pattern::Long:
      return 3;
    default:
      return -1;
  }
}
