#pragma once

#include <Arduino.h>
#include "../core/AppState.h"

class LedBar {
 public:
  void begin();
  void update(const AppState& state);
};
