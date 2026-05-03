#include "SensorInput.h"

#include "../config/Constants.h"
#include "../config/Pins.h"

namespace {
volatile uint32_t g_lastRpmEdgeUs = 0;
volatile uint32_t g_rpmPeriodUs = 0;

volatile uint32_t g_lastHallEdgeUs = 0;
volatile uint32_t g_hallPeriodUs = 0;
}  // namespace

void SensorInput::begin() {
  pinMode(pins::DEMO_RPM_ADC_PIN, INPUT);
  pinMode(pins::DEMO_SPEED_ADC_PIN, INPUT);

  if (pins::RPM_INPUT_PIN >= 0) {
    pinMode(pins::RPM_INPUT_PIN, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(pins::RPM_INPUT_PIN), onRpmEdge, FALLING);
  }
  if (pins::HALL_INPUT_PIN >= 0) {
    pinMode(pins::HALL_INPUT_PIN, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(pins::HALL_INPUT_PIN), onHallEdge, FALLING);
  }
}

void IRAM_ATTR SensorInput::onRpmEdge() {
  const uint32_t now = micros();
  g_rpmPeriodUs = now - g_lastRpmEdgeUs;
  g_lastRpmEdgeUs = now;
}

void IRAM_ATTR SensorInput::onHallEdge() {
  const uint32_t now = micros();
  g_hallPeriodUs = now - g_lastHallEdgeUs;
  g_lastHallEdgeUs = now;
}

void SensorInput::smoothGaugeTargets(float rpmTarget, float speedTarget, float a) {
  if (!gaugeFiltersPrimed_ || a >= 0.999f) {
    rpmFiltered_ = rpmTarget;
    speedFiltered_ = speedTarget;
    gaugeFiltersPrimed_ = true;
    return;
  }
  rpmFiltered_ += a * (rpmTarget - rpmFiltered_);
  speedFiltered_ += a * (speedTarget - speedFiltered_);
}

void SensorInput::update(AppState& state) {
  if (cfg::USE_DEMO_POTS) {
    const int rpmAdc = analogRead(pins::DEMO_RPM_ADC_PIN);
    const int speedAdc = analogRead(pins::DEMO_SPEED_ADC_PIN);

    const float rpmTarget = static_cast<float>(
        map(rpmAdc, 8191, 0, cfg::RPM_VALUE_MIN, cfg::RPM_VALUE_MAX));
    const float speedTarget = static_cast<float>(
        map(speedAdc, 8191, 0, cfg::SPEED_VALUE_MIN, cfg::SPEED_VALUE_MAX));

    smoothGaugeTargets(rpmTarget, speedTarget, cfg::smoothAlphaForPreset(state.gaugeSmoothPreset));

    state.rpmValue = static_cast<int>(rpmFiltered_ + 0.5f);
    state.speedValue = static_cast<int>(speedFiltered_ + 0.5f);
    if (state.rpmValue < cfg::RPM_VALUE_MIN) state.rpmValue = cfg::RPM_VALUE_MIN;
    if (state.rpmValue > cfg::RPM_VALUE_MAX) state.rpmValue = cfg::RPM_VALUE_MAX;
    if (state.speedValue < cfg::SPEED_VALUE_MIN) state.speedValue = cfg::SPEED_VALUE_MIN;
    if (state.speedValue > cfg::SPEED_VALUE_MAX) state.speedValue = cfg::SPEED_VALUE_MAX;

    state.rpmAngle = map(state.rpmValue, cfg::RPM_VALUE_MIN, cfg::RPM_VALUE_MAX,
                         cfg::RPM_ANGLE_MIN, cfg::RPM_ANGLE_MAX);
    state.speedAngle = map(state.speedValue, cfg::SPEED_VALUE_MIN, cfg::SPEED_VALUE_MAX,
                           cfg::SPEED_ANGLE_MIN, cfg::SPEED_ANGLE_MAX);
    return;
  }

  noInterrupts();
  const uint32_t rpmPeriodUs = g_rpmPeriodUs;
  const uint32_t hallPeriodUs = g_hallPeriodUs;
  const uint32_t lastRpmUs = g_lastRpmEdgeUs;
  const uint32_t lastHallUs = g_lastHallEdgeUs;
  interrupts();

  const uint32_t nowUs = micros();
  float rpm = 0.0f;
  float speed = 0.0f;

  if (rpmPeriodUs > 0 && (nowUs - lastRpmUs) < cfg::SIGNAL_TIMEOUT_US) {
    rpm = 60000000.0f / (rpmPeriodUs * cfg::RPM_PULSES_PER_REV);
  }

  if (hallPeriodUs > 0 && (nowUs - lastHallUs) < cfg::SIGNAL_TIMEOUT_US) {
    const float circMm = state.wheelDiameterMm * 3.14159265f;
    speed = (circMm * 3600.0f) / (hallPeriodUs * cfg::HALL_PULSES_PER_WHEEL_REV);
  }

  if (rpm < cfg::RPM_VALUE_MIN) rpm = cfg::RPM_VALUE_MIN;
  if (rpm > cfg::RPM_VALUE_MAX) rpm = cfg::RPM_VALUE_MAX;
  if (speed < cfg::SPEED_VALUE_MIN) speed = cfg::SPEED_VALUE_MIN;
  if (speed > cfg::SPEED_VALUE_MAX) speed = cfg::SPEED_VALUE_MAX;

  smoothGaugeTargets(rpm, speed, cfg::smoothAlphaForPreset(state.gaugeSmoothPreset));

  state.rpmValue = static_cast<int>(rpmFiltered_ + 0.5f);
  state.speedValue = static_cast<int>(speedFiltered_ + 0.5f);
  if (state.rpmValue < cfg::RPM_VALUE_MIN) state.rpmValue = cfg::RPM_VALUE_MIN;
  if (state.rpmValue > cfg::RPM_VALUE_MAX) state.rpmValue = cfg::RPM_VALUE_MAX;
  if (state.speedValue < cfg::SPEED_VALUE_MIN) state.speedValue = cfg::SPEED_VALUE_MIN;
  if (state.speedValue > cfg::SPEED_VALUE_MAX) state.speedValue = cfg::SPEED_VALUE_MAX;

  state.rpmAngle = map(state.rpmValue, cfg::RPM_VALUE_MIN, cfg::RPM_VALUE_MAX,
                       cfg::RPM_ANGLE_MIN, cfg::RPM_ANGLE_MAX);
  state.speedAngle = map(state.speedValue, cfg::SPEED_VALUE_MIN, cfg::SPEED_VALUE_MAX,
                         cfg::SPEED_ANGLE_MIN, cfg::SPEED_ANGLE_MAX);
}
