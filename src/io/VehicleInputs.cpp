#include "VehicleInputs.h"

#include "../config/Constants.h"
#include "../config/Pins.h"
#include "../persistence/PrefsStorage.h"

namespace {

void wrapMenuCursor(uint8_t& c, int delta, uint8_t itemCount) {
  if (itemCount == 0) return;
  int v = static_cast<int>(c) + delta;
  const int n = static_cast<int>(itemCount);
  while (v < 0) v += n;
  while (v >= n) v -= n;
  c = static_cast<uint8_t>(v);
}

uint8_t menuItemCount(St7735MenuScreen s) {
  switch (s) {
    case St7735MenuScreen::Root:
      return 5;
    case St7735MenuScreen::DiameterList:
      return 2;
    case St7735MenuScreen::LedRoot:
      return 5;
    case St7735MenuScreen::LedSmoothList:
      return 2;
    case St7735MenuScreen::TimesRoot:
      return 3;
    case St7735MenuScreen::Times0100List:
    case St7735MenuScreen::TimesQuarterList:
      return 7;
    case St7735MenuScreen::TripRoot:
      return 3;
    case St7735MenuScreen::Trip1Menu:
    case St7735MenuScreen::Trip2Menu:
      return 3;
    case St7735MenuScreen::LcdRoot:
      return 4;
    default:
      return 0;
  }
}

}  // namespace

void VehicleInputs::begin(PrefsStorage* prefs) {
  prefs_ = prefs;

  if (pins::NEUTRAL_INPUT_PIN >= 0) pinMode(pins::NEUTRAL_INPUT_PIN, INPUT_PULLUP);
  if (pins::OIL_INPUT_PIN >= 0) pinMode(pins::OIL_INPUT_PIN, INPUT_PULLUP);
  if (pins::LEFT_INDICATOR_PIN >= 0) pinMode(pins::LEFT_INDICATOR_PIN, INPUT_PULLUP);
  if (pins::RIGHT_INDICATOR_PIN >= 0) pinMode(pins::RIGHT_INDICATOR_PIN, INPUT_PULLUP);
  if (pins::HIGH_BEAM_INPUT_PIN >= 0) pinMode(pins::HIGH_BEAM_INPUT_PIN, INPUT_PULLUP);
  if (pins::LOW_BEAM_INPUT_PIN >= 0) pinMode(pins::LOW_BEAM_INPUT_PIN, INPUT_PULLUP);
  if (pins::POSITION_LIGHT_PIN >= 0) pinMode(pins::POSITION_LIGHT_PIN, INPUT_PULLUP);

  pinMode(pins::BTN_UP_PIN, INPUT_PULLUP);
  pinMode(pins::BTN_DOWN_PIN, INPUT_PULLUP);
  pinMode(pins::BTN_ENTER_PIN, INPUT_PULLUP);
}

void VehicleInputs::handleMenuEnterShort(AppState& state) {
  switch (state.st7735MenuScreen) {
    case St7735MenuScreen::Root:
      switch (state.menuCursor) {
        case 0:
          state.st7735MenuScreen = St7735MenuScreen::DiameterList;
          state.menuCursor = 0;
          break;
        case 1:
          state.st7735MenuScreen = St7735MenuScreen::LedRoot;
          state.menuCursor = 0;
          break;
        case 2:
          state.st7735MenuScreen = St7735MenuScreen::TimesRoot;
          state.menuCursor = 0;
          break;
        case 3:
          state.st7735MenuScreen = St7735MenuScreen::TripRoot;
          state.menuCursor = 0;
          break;
        case 4:
          state.st7735MenuScreen = St7735MenuScreen::LcdRoot;
          state.menuCursor = 0;
          break;
        default:
          break;
      }
      break;

    case St7735MenuScreen::DiameterList:
      if (state.menuCursor == 0) {
        state.st7735MenuScreen = St7735MenuScreen::DiameterEdit;
      } else {
        state.st7735MenuScreen = St7735MenuScreen::Root;
        state.menuCursor = 0;
      }
      break;

    case St7735MenuScreen::DiameterEdit:
      if (prefs_) {
        prefs_->saveWheelDiameterMm(state.wheelDiameterMm);
      }
      state.st7735MenuScreen = St7735MenuScreen::DiameterList;
      state.menuCursor = 0;
      break;

    case St7735MenuScreen::LedRoot:
      switch (state.menuCursor) {
        case 0:
          state.ledBarProfile = 1;
          if (prefs_) prefs_->saveLedBarProfile(1);
          break;
        case 1:
          state.ledBarProfile = 2;
          if (prefs_) prefs_->saveLedBarProfile(2);
          break;
        case 2:
          state.ledBarProfile = 3;
          if (prefs_) prefs_->saveLedBarProfile(3);
          break;
        case 3:
          state.st7735MenuScreen = St7735MenuScreen::LedSmoothList;
          state.menuCursor = 0;
          break;
        case 4:
          state.st7735MenuScreen = St7735MenuScreen::Root;
          state.menuCursor = 1;
          break;
        default:
          break;
      }
      break;

    case St7735MenuScreen::LedSmoothList:
      if (state.menuCursor == 0) {
        state.st7735MenuScreen = St7735MenuScreen::LedSmoothEdit;
      } else {
        state.st7735MenuScreen = St7735MenuScreen::LedRoot;
        state.menuCursor = 3;
      }
      break;

    case St7735MenuScreen::LedSmoothEdit:
      if (prefs_) {
        prefs_->saveGaugeSmoothPreset(state.gaugeSmoothPreset);
      }
      state.st7735MenuScreen = St7735MenuScreen::LedSmoothList;
      state.menuCursor = 0;
      break;

    case St7735MenuScreen::TimesRoot:
      switch (state.menuCursor) {
        case 0:
          state.st7735MenuScreen = St7735MenuScreen::Times0100List;
          state.menuCursor = 0;
          break;
        case 1:
          state.st7735MenuScreen = St7735MenuScreen::TimesQuarterList;
          state.menuCursor = 0;
          break;
        case 2:
          state.st7735MenuScreen = St7735MenuScreen::Root;
          state.menuCursor = 2;
          break;
        default:
          break;
      }
      break;

    case St7735MenuScreen::Times0100List:
      if (state.menuCursor == 5) {
        state.st7735MenuScreen = St7735MenuScreen::TimesRoot;
        state.menuCursor = 0;
      } else if (state.menuCursor == 6) {
        // Szkielet: zerowanie listy 0–100 — zapis do NVS po dodaniu pomiaru.
      }
      break;

    case St7735MenuScreen::TimesQuarterList:
      if (state.menuCursor == 5) {
        state.st7735MenuScreen = St7735MenuScreen::TimesRoot;
        state.menuCursor = 0;
      } else if (state.menuCursor == 6) {
        // Szkielet: zerowanie 1/4 mili — zapis do NVS po dodaniu pomiaru.
      }
      break;

    case St7735MenuScreen::TripRoot:
      switch (state.menuCursor) {
        case 0:
          state.st7735MenuScreen = St7735MenuScreen::Trip1Menu;
          state.menuCursor = 0;
          break;
        case 1:
          state.st7735MenuScreen = St7735MenuScreen::Trip2Menu;
          state.menuCursor = 0;
          break;
        case 2:
          state.st7735MenuScreen = St7735MenuScreen::Root;
          state.menuCursor = 3;
          break;
        default:
          break;
      }
      break;

    case St7735MenuScreen::Trip1Menu:
      if (state.menuCursor == 1) {
        state.st7735MenuScreen = St7735MenuScreen::TripRoot;
        state.menuCursor = 0;
      } else if (state.menuCursor == 2) {
        state.tripKm[0] = 0.f;
        if (prefs_) prefs_->saveTripKm(0, 0.f);
      }
      break;

    case St7735MenuScreen::Trip2Menu:
      if (state.menuCursor == 1) {
        state.st7735MenuScreen = St7735MenuScreen::TripRoot;
        state.menuCursor = 0;
      } else if (state.menuCursor == 2) {
        state.tripKm[1] = 0.f;
        if (prefs_) prefs_->saveTripKm(1, 0.f);
      }
      break;

    case St7735MenuScreen::LcdRoot:
      switch (state.menuCursor) {
        case 0:
          state.lcdTheme = 0;
          if (prefs_) prefs_->saveLcdTheme(0);
          break;
        case 1:
          state.lcdTheme = 1;
          if (prefs_) prefs_->saveLcdTheme(1);
          break;
        case 2:
          state.lcdTheme = 2;
          if (prefs_) prefs_->saveLcdTheme(2);
          break;
        case 3:
          state.st7735MenuScreen = St7735MenuScreen::Root;
          state.menuCursor = 4;
          break;
        default:
          break;
      }
      break;

    default:
      break;
  }
}

void VehicleInputs::touchMenuInteraction(AppState& state, uint32_t nowMs) {
  state.menuLastInteractionMs = nowMs;
  state.st7735NeedsRedraw = true;
}

void VehicleInputs::update(AppState& state) {
  state.neutral = readOptoPin(pins::NEUTRAL_INPUT_PIN);
  state.oilPressureLow = readOptoPin(pins::OIL_INPUT_PIN);
  state.leftIndicator = readOptoPin(pins::LEFT_INDICATOR_PIN);
  state.rightIndicator = readOptoPin(pins::RIGHT_INDICATOR_PIN);
  state.highBeam = readOptoPin(pins::HIGH_BEAM_INPUT_PIN);
  state.lowBeam = readOptoPin(pins::LOW_BEAM_INPUT_PIN);
  state.positionLight = readOptoPin(pins::POSITION_LIGHT_PIN);

  updateSetupButtons(state);
}

bool VehicleInputs::readOptoPin(int pin) const {
  if (pin < 0) return false;
  const bool level = (digitalRead(pin) == HIGH);
  return cfg::OPTO_ACTIVE_LOW ? !level : level;
}

void VehicleInputs::handleWheelAdjust(AppState& state, uint32_t now, bool up, bool down) {
  if (up && down) {
    wheelHoldPrimed_ = false;
    return;
  }
  if (!up && !down) {
    wheelHoldPrimed_ = false;
    return;
  }

  const uint32_t repeatMs = cfg::BUTTON_WHEEL_REPEAT_MS;

  if (!wheelHoldPrimed_) {
    wheelHoldPrimed_ = true;
    wheelRepeatGateMs_ = now;
    if (up) {
      state.wheelDiameterMm += cfg::WHEEL_DIAMETER_STEP_MM;
    } else {
      state.wheelDiameterMm -= cfg::WHEEL_DIAMETER_STEP_MM;
    }
  } else if (now - wheelRepeatGateMs_ >= repeatMs) {
    wheelRepeatGateMs_ = now;
    if (up) {
      state.wheelDiameterMm += cfg::WHEEL_DIAMETER_STEP_MM;
    } else {
      state.wheelDiameterMm -= cfg::WHEEL_DIAMETER_STEP_MM;
    }
  }

  if (state.wheelDiameterMm < cfg::WHEEL_DIAMETER_MIN_MM) {
    state.wheelDiameterMm = cfg::WHEEL_DIAMETER_MIN_MM;
  }
  if (state.wheelDiameterMm > cfg::WHEEL_DIAMETER_MAX_MM) {
    state.wheelDiameterMm = cfg::WHEEL_DIAMETER_MAX_MM;
  }
  state.st7735NeedsRedraw = true;
}

void VehicleInputs::updateSetupButtons(AppState& state) {
  const uint32_t now = millis();

  if (state.st7735MenuScreen == St7735MenuScreen::None) {
    state.st7735MenuScreen = St7735MenuScreen::Root;
  }

  const bool enterDown = digitalRead(pins::BTN_ENTER_PIN) == LOW;
  const bool up = digitalRead(pins::BTN_UP_PIN) == LOW;
  const bool down = digitalRead(pins::BTN_DOWN_PIN) == LOW;
  const bool inMenu = (state.st7735MenuScreen != St7735MenuScreen::None);

  if (inMenu) {
    const bool enterPress = enterDown && !prevEnterDown_;
    const bool upPress = up && !prevUp_;
    const bool downPress = down && !prevDown_;
    if (enterPress || upPress || downPress) {
      touchMenuInteraction(state, now);
    }
  }

  if (!enterDown && prevEnterDown_) {
    const uint32_t dur = now - enterDownStartMs_;
    if (dur >= 30 && dur < cfg::MENU_OK_SHORT_RELEASE_MAX_MS && inMenu) {
      handleMenuEnterShort(state);
      state.st7735NeedsRedraw = true;
    }
  }

  if (enterDown && !prevEnterDown_) {
    enterDownStartMs_ = now;
  }

  if (inMenu) {
    const uint8_t n = menuItemCount(state.st7735MenuScreen);
    if (up && !prevUp_ && !down) {
      if (state.st7735MenuScreen == St7735MenuScreen::LedSmoothEdit) {
        state.gaugeSmoothPreset = (state.gaugeSmoothPreset + GAUGE_SMOOTH_PRESET_COUNT - 1) % GAUGE_SMOOTH_PRESET_COUNT;
      } else if (n > 0) {
        wrapMenuCursor(state.menuCursor, -1, n);
      }
    }
    if (down && !prevDown_ && !up) {
      if (state.st7735MenuScreen == St7735MenuScreen::LedSmoothEdit) {
        state.gaugeSmoothPreset = (state.gaugeSmoothPreset + 1) % GAUGE_SMOOTH_PRESET_COUNT;
      } else if (n > 0) {
        wrapMenuCursor(state.menuCursor, 1, n);
      }
    }

    if (state.st7735MenuScreen == St7735MenuScreen::DiameterEdit) {
      handleWheelAdjust(state, now, up, down);
    }

    wheelHoldPrimed_ =
        (state.st7735MenuScreen == St7735MenuScreen::DiameterEdit) ? wheelHoldPrimed_ : false;
    prevEnterDown_ = enterDown;
    prevUp_ = up;
    prevDown_ = down;
    prevUpDownBoth_ = up && down;
    return;
  }

  wheelHoldPrimed_ = false;
  prevEnterDown_ = enterDown;
  prevUp_ = up;
  prevDown_ = down;
  prevUpDownBoth_ = up && down;
}
