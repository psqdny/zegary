#include "GaugeRenderer.h"

#include "../../RPM_0-9_18x25.h"
#include "../../RPM_backg_240x240.h"
#include "../../RPM_needle_80x110p40x110.h"
#include "../../SPEED_0-9_30x44.h"
#include "../../SPEED_backg_240x240.h"
#include "../../SPEED_needle_100x110p50x110.h"
#include "../../SPEED_odo_0-9_14x22.h"
#include "../config/Constants.h"
#include "../config/Pins.h"

namespace {

void pulseResetLine(int pin) {
  if (pin < 0) return;
  pinMode(pin, OUTPUT);
  digitalWrite(pin, HIGH);
  delay(5);
  digitalWrite(pin, LOW);
  delay(20);
  digitalWrite(pin, HIGH);
  delay(120);
}

void assertGc9ChipSelectsIdle() {
  // Drive both CS high before shared reset / init to avoid random panel latching.
  if (pins::TFT_RPM_CS >= 0) {
    pinMode(pins::TFT_RPM_CS, OUTPUT);
    digitalWrite(pins::TFT_RPM_CS, HIGH);
  }
  if (pins::TFT_SPEED_CS >= 0) {
    pinMode(pins::TFT_SPEED_CS, OUTPUT);
    digitalWrite(pins::TFT_SPEED_CS, HIGH);
  }
}

}  // namespace

void GaugeRenderer::pulseGc9a01Resets() {
  pulseResetLine(pins::TFT_RPM_RST);
  pulseResetLine(pins::TFT_SPEED_RST);
}

GaugeRenderer::GaugeRenderer()
    : rpmBackg_(&rpmDisplay_),
      rpmNeedle_(&rpmDisplay_),
      rpmValue_(&rpmDisplay_),
      speedBackg_(&speedDisplay_),
      speedNeedle_(&speedDisplay_),
      speedValue_(&speedDisplay_),
      speedOdometer_(&speedDisplay_) {}

GaugeRenderer::RpmDisplay::RpmDisplay() {
  auto cfg = bus_.config();
  cfg.spi_host = SPI2_HOST;
  cfg.spi_mode = 0;
  cfg.freq_write = cfg::GC9A01_SPI_WRITE_HZ;
  cfg.freq_read = 16000000;
  cfg.spi_3wire = false;
  cfg.use_lock = true;
  cfg.dma_channel = 1;
  cfg.pin_sclk = pins::TFT_SCLK;
  cfg.pin_mosi = pins::TFT_MOSI;
  cfg.pin_miso = pins::TFT_MISO;
  cfg.pin_dc = pins::TFT_DC;
  bus_.config(cfg);

  panel_.setBus(&bus_);
  auto pcfg = panel_.config();
  pcfg.pin_cs = pins::TFT_RPM_CS;
  pcfg.pin_rst = pins::TFT_RPM_RST;
  pcfg.pin_busy = -1;
  pcfg.memory_width = 240;
  pcfg.memory_height = 240;
  pcfg.panel_width = 240;
  pcfg.panel_height = 240;
  pcfg.invert = true;
  pcfg.rgb_order = 0;
  panel_.config(pcfg);
  setPanel(&panel_);
}

GaugeRenderer::SpeedDisplay::SpeedDisplay() {
  auto cfg = bus_.config();
  cfg.spi_host = SPI2_HOST;
  cfg.spi_mode = 0;
  cfg.freq_write = cfg::GC9A01_SPI_WRITE_HZ;
  cfg.freq_read = 16000000;
  cfg.spi_3wire = false;
  cfg.use_lock = true;
  cfg.dma_channel = 1;
  cfg.pin_sclk = pins::TFT_SCLK;
  cfg.pin_mosi = pins::TFT_MOSI;
  cfg.pin_miso = pins::TFT_MISO;
  cfg.pin_dc = pins::TFT_DC;
  bus_.config(cfg);

  panel_.setBus(&bus_);
  auto pcfg = panel_.config();
  pcfg.pin_cs = pins::TFT_SPEED_CS;
  pcfg.pin_rst = pins::TFT_SPEED_RST;
  pcfg.pin_busy = -1;
  pcfg.memory_width = 240;
  pcfg.memory_height = 240;
  pcfg.panel_width = 240;
  pcfg.panel_height = 240;
  pcfg.invert = true;
  pcfg.rgb_order = 0;
  panel_.config(pcfg);
  setPanel(&panel_);
}

void GaugeRenderer::begin() {
  delay(150);  // Let rails/bulk caps settle after USB attach / reset.
  assertGc9ChipSelectsIdle();
  // Osobne RST na każdą tarczę GC9A01 — puls stabilizuje zimny start.
  pulseGc9a01Resets();

  rpmDisplay_.init();
  delay(50);
  rpmDisplay_.setRotation(1);
  rpmDisplay_.fillScreen(TFT_BLACK);
  rpmDisplay_.setTextSize(2);
  rpmDisplay_.setTextColor(TFT_WHITE, TFT_BLACK);
  rpmDisplay_.setFont(&fonts::Font2);
  // Same reliability trick as SPEED: some GC9A01 units need a second init pass.
  delay(80);
  rpmDisplay_.init();
  delay(50);
  rpmDisplay_.setRotation(1);
  rpmDisplay_.fillScreen(TFT_BLACK);
  rpmDisplay_.setTextSize(2);
  rpmDisplay_.setTextColor(TFT_WHITE, TFT_BLACK);
  rpmDisplay_.setFont(&fonts::Font2);

  speedDisplay_.init();
  delay(50);
  speedDisplay_.setRotation(3);
  speedDisplay_.fillScreen(TFT_BLACK);
  // Drugi init — część modułów GC9A01 na współdzielonym SPI.
  delay(80);
  speedDisplay_.init();
  delay(50);
  speedDisplay_.setRotation(3);
  speedDisplay_.fillScreen(TFT_BLACK);

  configureSprites();
  rebuildBackgroundLayers();
  pushToPanels();
}

void GaugeRenderer::configureSprites() {
  rpmBackg_.setColorDepth(16);
  rpmBackg_.setPsram(true);
  rpmBackg_.createSprite(240, 240);

  rpmNeedle_.setColorDepth(16);
  rpmNeedle_.setPsram(false);
  rpmNeedle_.createSprite(80, 110);
  rpmNeedle_.setPivot(40, 110);
  rpmNeedle_.fillScreen(TFT_BLACK);
  rpmNeedle_.pushImage(0, 0, 80, 110, needle_RPM, TFT_BLACK);

  rpmValue_.setColorDepth(16);
  rpmValue_.setPsram(false);
  rpmValue_.createSprite(5 * 19, 25);

  speedBackg_.setColorDepth(16);
  speedBackg_.setPsram(true);
  speedBackg_.createSprite(240, 240);

  speedNeedle_.setColorDepth(16);
  speedNeedle_.setPsram(false);
  speedNeedle_.createSprite(100, 110);
  speedNeedle_.setPivot(50, 110);
  speedNeedle_.fillScreen(TFT_WHITE);
  speedNeedle_.pushImage(0, 0, 100, 110, needle_SPEED, TFT_WHITE);

  speedValue_.setColorDepth(16);
  speedValue_.setPsram(false);
  speedValue_.createSprite(3 * 31, 44);

  speedOdometer_.setColorDepth(16);
  speedOdometer_.setPsram(false);
  speedOdometer_.createSprite(6 * 15 + 10, 22);
}

void GaugeRenderer::rebuildBackgroundLayers() {
  rpmBackg_.pushImage(0, 0, 240, 240, tarcza_RPM);
  speedBackg_.pushImage(0, 0, 240, 240, tarcza_SPEED);
}

void GaugeRenderer::composeNeedles(const AppState& state) {
  rpmNeedle_.pushRotateZoom(&rpmBackg_, cfg::GAUGE_CENTER_X, cfg::GAUGE_CENTER_Y,
                            state.rpmAngle % 360, 1.0f, 1.0f, TFT_BLACK);

  speedNeedle_.pushRotateZoom(&speedBackg_, cfg::GAUGE_CENTER_X, cfg::GAUGE_CENTER_Y,
                              state.speedAngle % 360, 1.0f, 1.0f, TFT_BLACK);
}

void GaugeRenderer::composeDigits(const AppState& state) {
  static const uint16_t* const rpmDigits[10] = {RPM_0, RPM_1, RPM_2, RPM_3, RPM_4,
                                                 RPM_5, RPM_6, RPM_7, RPM_8, RPM_9};
  static const uint16_t* const speedDigits[10] = {SPEED_0, SPEED_1, SPEED_2, SPEED_3, SPEED_4,
                                                   SPEED_5, SPEED_6, SPEED_7, SPEED_8, SPEED_9};
  static const uint16_t* const odoDigits[10] = {SPEED_odo_0, SPEED_odo_1, SPEED_odo_2, SPEED_odo_3, SPEED_odo_4,
                                                 SPEED_odo_5, SPEED_odo_6, SPEED_odo_7, SPEED_odo_8, SPEED_odo_9};

  int rpm = state.rpmValue;
  if (rpm < 0) rpm = 0;
  if (rpm > 11000) rpm = 11000;

  int speed = state.speedValue;
  if (speed < 0) speed = 0;
  if (speed > 200) speed = 200;

  rpmValue_.fillScreen(TFT_BLACK);
  int rpmDigitsCount = 1;
  if (rpm >= 10000) rpmDigitsCount = 5;
  else if (rpm >= 1000) rpmDigitsCount = 4;
  else if (rpm >= 100) rpmDigitsCount = 3;
  else if (rpm >= 10) rpmDigitsCount = 2;

  const int rpmDigitPitch = 19;
  const int rpmSpriteWidth = 5 * rpmDigitPitch;
  const int rpmBlockWidth = rpmDigitsCount * rpmDigitPitch;
  const int rpmStartX = (rpmSpriteWidth - rpmBlockWidth) / 2;
  int rpmDivider = 1;
  for (int i = 1; i < rpmDigitsCount; ++i) {
    rpmDivider *= 10;
  }
  for (int i = 0; i < rpmDigitsCount; ++i) {
    const int digit = (rpm / rpmDivider) % 10;
    rpmValue_.pushImage(rpmStartX + i * rpmDigitPitch, 0, 18, 25, rpmDigits[digit], TFT_BLACK);
    rpmDivider /= 10;
  }
  rpmValue_.pushSprite(&rpmBackg_, cfg::GAUGE_CENTER_X - 47, cfg::GAUGE_CENTER_Y + 64, TFT_BLACK);

  speedValue_.fillScreen(TFT_BLACK);
  int speedDigitsCount = 1;
  if (speed >= 100) speedDigitsCount = 3;
  else if (speed >= 10) speedDigitsCount = 2;

  const int speedDigitPitch = 31;
  const int speedSpriteWidth = 3 * speedDigitPitch;
  const int speedBlockWidth = speedDigitsCount * speedDigitPitch;
  const int speedStartX = (speedSpriteWidth - speedBlockWidth) / 2;
  int speedDivider = (speedDigitsCount == 3) ? 100 : (speedDigitsCount == 2) ? 10 : 1;
  for (int i = 0; i < speedDigitsCount; ++i) {
    const int digit = (speed / speedDivider) % 10;
    speedValue_.pushImage(speedStartX + i * speedDigitPitch, 0, 30, 44, speedDigits[digit], TFT_BLACK);
    speedDivider /= 10;
  }
  speedValue_.pushSprite(&speedBackg_, cfg::GAUGE_CENTER_X - 45, cfg::GAUGE_CENTER_Y - 22,
                         TFT_BLACK);

  speedOdometer_.fillScreen(TFT_BLACK);
  uint32_t odo = state.odometer % 1000000UL;
  for (int slot = 0; slot < 6; ++slot) {
    const uint32_t divider = (slot == 0) ? 100000UL
                             : (slot == 1) ? 10000UL
                             : (slot == 2) ? 1000UL
                             : (slot == 3) ? 100UL
                             : (slot == 4) ? 10UL
                                           : 1UL;
    const int digit = (odo / divider) % 10;
    const int x = (slot == 5) ? slot * 15 + 5 : slot * 15;
    speedOdometer_.pushImage(x, 0, 14, 22, odoDigits[digit]);
  }
  speedOdometer_.pushSprite(&speedBackg_, cfg::GAUGE_CENTER_X - 45, cfg::GAUGE_CENTER_Y + 72);
}

void GaugeRenderer::pushToPanels() {
  rpmBackg_.pushSprite(&rpmDisplay_, 0, 0);
  speedBackg_.pushSprite(&speedDisplay_, 0, 0);
}

void GaugeRenderer::render(const AppState& state) {
  // With this project structure, this is the only place where frame composition happens.
  rebuildBackgroundLayers();
  composeNeedles(state);
  composeDigits(state);
  pushToPanels();
}
