#include "Scheduler.h"

PeriodicTask::PeriodicTask(uint32_t intervalMs)
    : intervalMs_(intervalMs), lastRunMs_(0) {}

bool PeriodicTask::ready(uint32_t nowMs) {
  if (nowMs - lastRunMs_ < intervalMs_) {
    return false;
  }
  lastRunMs_ = nowMs;
  return true;
}
