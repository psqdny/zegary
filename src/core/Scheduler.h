#pragma once

#include <Arduino.h>

class PeriodicTask {
 public:
  explicit PeriodicTask(uint32_t intervalMs);
  bool ready(uint32_t nowMs);

 private:
  uint32_t intervalMs_;
  uint32_t lastRunMs_;
};
