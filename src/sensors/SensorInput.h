#pragma once

#include <Arduino.h>
#include "../core/AppState.h"

class SensorInput {
 public:
  void begin();
  void update(AppState& state);

 private:
  static void IRAM_ATTR onRpmEdge();
  static void IRAM_ATTR onHallEdge();

  void smoothGaugeTargets(float rpmTarget, float speedTarget, float smoothAlpha);

  float rpmFiltered_ = 0.0f;
  float speedFiltered_ = 0.0f;
  bool gaugeFiltersPrimed_ = false;
};
