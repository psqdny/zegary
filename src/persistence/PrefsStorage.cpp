#include "PrefsStorage.h"

#include <Preferences.h>

#include "../config/Constants.h"

namespace {

Preferences prefs;

uint32_t encodeTripKm(float km) {
  if (km < 0.f) km = 0.f;
  if (km > cfg::TRIP_MAX_KM) km = cfg::TRIP_MAX_KM;
  return static_cast<uint32_t>(km * 100.f + 0.5f);
}

float decodeTripKm(uint32_t v) {
  return static_cast<float>(v) / 100.f;
}

}  // namespace

void PrefsStorage::begin() {
  if (begun_) return;
  prefs.begin("zeg", false);
  begun_ = true;
}

void PrefsStorage::load(AppState& state) {
  if (!begun_) begin();

  const uint32_t wh = prefs.getUInt("wh_mm", 0);
  if (wh >= static_cast<uint32_t>(cfg::WHEEL_DIAMETER_MIN_MM) &&
      wh <= static_cast<uint32_t>(cfg::WHEEL_DIAMETER_MAX_MM)) {
    state.wheelDiameterMm = static_cast<float>(wh);
  }

  const uint8_t led = prefs.getUChar("led_pf", 0);
  if (led == 1u || led == 2u || led == 3u) {
    state.ledBarProfile = led;
  }

  const uint8_t sm = prefs.getUChar("sm_pr", 255);
  if (sm <= 2u) {
    state.gaugeSmoothPreset = sm;
  }

  const uint8_t th = prefs.getUChar("lcd_th", 255);
  if (th <= 2u) {
    state.lcdTheme = th;
  }

  state.tripKm[0] = decodeTripKm(prefs.getUInt("t1_ckm", 0));
  state.tripKm[1] = decodeTripKm(prefs.getUInt("t2_ckm", 0));
  if (state.tripKm[0] > cfg::TRIP_MAX_KM) state.tripKm[0] = 0.f;
  if (state.tripKm[1] > cfg::TRIP_MAX_KM) state.tripKm[1] = 0.f;
}

void PrefsStorage::saveWheelDiameterMm(float mm) {
  if (!begun_) begin();
  if (mm < cfg::WHEEL_DIAMETER_MIN_MM) mm = cfg::WHEEL_DIAMETER_MIN_MM;
  if (mm > cfg::WHEEL_DIAMETER_MAX_MM) mm = cfg::WHEEL_DIAMETER_MAX_MM;
  prefs.putUInt("wh_mm", static_cast<uint32_t>(mm + 0.5f));
}

void PrefsStorage::saveLedBarProfile(uint8_t profile) {
  if (!begun_) begin();
  if (profile != 1u && profile != 2u && profile != 3u) return;
  prefs.putUChar("led_pf", profile);
}

void PrefsStorage::saveGaugeSmoothPreset(uint8_t preset) {
  if (!begun_) begin();
  if (preset > 2u) return;
  prefs.putUChar("sm_pr", preset);
}

void PrefsStorage::saveLcdTheme(uint8_t theme) {
  if (!begun_) begin();
  if (theme > 2u) return;
  prefs.putUChar("lcd_th", theme);
}

void PrefsStorage::saveTripKm(uint8_t tripIndex, float km) {
  if (!begun_) begin();
  if (tripIndex > 1u) return;
  if (km < 0.f) km = 0.f;
  if (km > cfg::TRIP_MAX_KM) km = cfg::TRIP_MAX_KM;
  const uint32_t enc = encodeTripKm(km);
  if (tripIndex == 0) {
    prefs.putUInt("t1_ckm", enc);
  } else {
    prefs.putUInt("t2_ckm", enc);
  }
}
