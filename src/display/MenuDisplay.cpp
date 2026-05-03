#include "MenuDisplay.h"

#include <stdio.h>

#include "../config/Constants.h"
#include "../config/Pins.h"

namespace {

void rgbBandGeometry(int h, int* band, int* yMid, int* yBot) {
  *band = h / 3;
  *yMid = *band;
  *yBot = (*band) * 2;
}

}  // namespace

MenuDisplay::St7735Display::St7735Display() {
  auto cfg = bus_.config();
  cfg.spi_host = SPI2_HOST;
  cfg.spi_mode = 0;
  cfg.freq_write = 27000000;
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
  pcfg.pin_cs = pins::TFT_MENU_CS;
  pcfg.pin_rst = pins::TFT_MENU_RST;
  pcfg.pin_busy = -1;
  pcfg.memory_width = 128;
  pcfg.memory_height = 160;
  pcfg.panel_width = 80;
  pcfg.panel_height = 160;
  pcfg.offset_x = 24;
  pcfg.offset_y = 0;
  pcfg.offset_rotation = 0;
  pcfg.invert = cfg::ST7735_PANEL_INVERT;
  pcfg.rgb_order = (cfg::ST7735_RGB_ORDER != 0);
  panel_.config(pcfg);
  setPanel(&panel_);
}

void MenuDisplay::begin() {
  display_.init();
  display_.setRotation(0);
  display_.fillScreen(TFT_BLACK);
}

void MenuDisplay::drawStripeTestRgbBands() {
  const int w = display_.width();
  const int h = display_.height();
  int band = 0;
  int yMid = 0;
  int yBot = 0;
  rgbBandGeometry(h, &band, &yMid, &yBot);
  display_.fillScreen(TFT_BLACK);
  display_.fillRect(0, 0, w, band, TFT_RED);
  display_.fillRect(0, yMid, w, band, TFT_GREEN);
  display_.fillRect(0, yBot, w, h - yBot, TFT_BLUE);
}

void MenuDisplay::drawStripeTestBlackLabels() {
  const int w = display_.width();
  const int h = display_.height();
  int band = 0;
  int yMid = 0;
  int yBot = 0;
  rgbBandGeometry(h, &band, &yMid, &yBot);
  const int cx = w / 2;

  display_.fillScreen(TFT_BLACK);
  display_.setTextDatum(middle_center);
  display_.setFont(&fonts::Font2);

  display_.setTextColor(TFT_RED, TFT_BLACK);
  display_.drawString("RED", cx, band / 2);

  display_.setTextColor(TFT_GREEN, TFT_BLACK);
  display_.drawString("GREEN", cx, yMid + band / 2);

  display_.setTextColor(TFT_BLUE, TFT_BLACK);
  display_.drawString("BLUE", cx, yBot + (h - yBot) / 2);
}

void MenuDisplay::drawStripeTestWhiteLabels() {
  const int w = display_.width();
  const int h = display_.height();
  int band = 0;
  int yMid = 0;
  int yBot = 0;
  rgbBandGeometry(h, &band, &yMid, &yBot);
  const int cx = w / 2;

  display_.fillScreen(TFT_WHITE);
  display_.setTextDatum(middle_center);
  display_.setFont(&fonts::Font2);

  display_.setTextColor(TFT_RED, TFT_WHITE);
  display_.drawString("RED", cx, band / 2);

  display_.setTextColor(TFT_GREEN, TFT_WHITE);
  display_.drawString("GREEN", cx, yMid + band / 2);

  display_.setTextColor(TFT_BLUE, TFT_WHITE);
  display_.drawString("BLUE", cx, yBot + (h - yBot) / 2);
}

void MenuDisplay::showColorStripeTest() {
  drawStripeTestRgbBands();
}

void MenuDisplay::resetStripeTestCycle(uint32_t nowMs) {
  stripeTestAnchorMs_ = nowMs;
  stripeTestLastPhase_ = 0xFF;
  tickStripeTest(nowMs);
}

void MenuDisplay::tickStripeTest(uint32_t nowMs) {
  if (stripeTestAnchorMs_ == 0) {
    stripeTestAnchorMs_ = nowMs;
  }
  const uint32_t elapsed = nowMs - stripeTestAnchorMs_;
  const uint32_t phaseMs = cfg::ST7735_STRIPE_TEST_PHASE_MS;
  const unsigned phase = static_cast<unsigned>((elapsed / phaseMs) % 3U);
  if (phase == stripeTestLastPhase_) return;
  stripeTestLastPhase_ = static_cast<uint8_t>(phase);
  switch (phase) {
    case 0:
      drawStripeTestRgbBands();
      break;
    case 1:
      drawStripeTestBlackLabels();
      break;
    case 2:
      drawStripeTestWhiteLabels();
      break;
    default:
      break;
  }
}

namespace {

/** Zone fill uses same TFT_* path as stripe test (proven on your panel). */
uint32_t rpmZoneFillColor(int rpm) {
  if (rpm > 6000) return TFT_RED;
  if (rpm > 3000) return TFT_GREEN;
  return TFT_BLUE;
}

}  // namespace

void MenuDisplay::showButtonTestIdle() {
  display_.fillScreen(TFT_BLACK);
}

namespace {

const char* smoothPresetLabel(uint8_t preset) {
  switch (preset) {
    case 0:
      return "Wylacz";
    case 1:
      return "Sredni";
    case 2:
      return "Plynny";
    default:
      return "?";
  }
}

}  // namespace

void MenuDisplay::drawMenuList(const char* title, const char* const* lines, uint8_t count, uint8_t selected,
                               const char* footer) {
  const int w = display_.width();
  const int h = display_.height();
  display_.fillScreen(TFT_BLACK);

  display_.setFont(&fonts::Font2);
  display_.setTextDatum(top_center);
  display_.setTextColor(TFT_CYAN, TFT_BLACK);
  display_.drawString(title, w / 2, 2);

  const int y0 = 20;
  const int lineH = count > 5 ? 14 : 17;
  for (uint8_t i = 0; i < count; ++i) {
    const int y = y0 + static_cast<int>(i) * lineH;
    if (i == selected) {
      display_.fillRect(1, y - 1, w - 2, lineH, TFT_NAVY);
    }
    display_.setTextDatum(middle_left);
    display_.setTextColor(i == selected ? TFT_YELLOW : TFT_WHITE, i == selected ? TFT_NAVY : TFT_BLACK);
    display_.drawString(lines[i], 3, y + lineH / 2 - 1);
  }

  display_.setFont(&fonts::Font0);
  display_.setTextDatum(bottom_center);
  display_.setTextColor(TFT_LIGHTGREY, TFT_BLACK);
  display_.drawString(footer, w / 2, h - 2);
}

void MenuDisplay::showMenuRoot(uint8_t sel) {
  const char* lines[] = {"Srednica", "LED bar", "Czasy", "Trip", "LCD"};
  drawMenuList("MENU", lines, 5, sel, "UP/DN OK");
}

void MenuDisplay::showMenuDiameterList(float wheelMm, uint8_t sel) {
  static char lineVal[20];
  snprintf(lineVal, sizeof(lineVal), "%d mm", static_cast<int>(wheelMm + 0.5f));
  const char* lines[] = {lineVal, "EXIT"};
  drawMenuList("Srednica", lines, 2, sel, "OK=zmiana");
}

void MenuDisplay::showMenuDiameterEdit(float wheelMm) {
  const int w = display_.width();
  const int h = display_.height();
  display_.fillScreen(TFT_BLACK);

  char valBuf[20];
  snprintf(valBuf, sizeof(valBuf), "%d mm", static_cast<int>(wheelMm + 0.5f));

  display_.setFont(&fonts::Font2);
  display_.setTextDatum(top_center);
  display_.setTextColor(TFT_WHITE, TFT_BLACK);
  display_.drawString("Srednica", w / 2, 8);

  display_.setFont(&fonts::Font4);
  display_.setTextDatum(middle_center);
  display_.setTextColor(TFT_GREEN, TFT_BLACK);
  display_.drawString(valBuf, w / 2, h / 2);

  display_.setFont(&fonts::Font0);
  display_.setTextDatum(bottom_center);
  display_.setTextColor(TFT_LIGHTGREY, TFT_BLACK);
  display_.drawString("UP/DOWN OK=zapis", w / 2, h - 3);
}

void MenuDisplay::showMenuLedRoot(uint8_t sel, uint8_t ledProfile) {
  static char l1[16];
  static char l2[16];
  static char l3[16];
  snprintf(l1, sizeof(l1), "Set 1%s", ledProfile == 1u ? " *" : "");
  snprintf(l2, sizeof(l2), "Set 2%s", ledProfile == 2u ? " *" : "");
  snprintf(l3, sizeof(l3), "Set 3%s", ledProfile == 3u ? " *" : "");
  const char* lines[] = {l1, l2, l3, "Wygladz.", "EXIT"};
  drawMenuList("LED bar", lines, 5, sel, "OK");
}

void MenuDisplay::showMenuLedSmoothList(uint8_t sel, uint8_t preset) {
  static char linePreset[24];
  snprintf(linePreset, sizeof(linePreset), "Stan:%s", smoothPresetLabel(preset));
  const char* lines[] = {linePreset, "EXIT"};
  drawMenuList("Wygladz.", lines, 2, sel, "OK=edyt.");
}

void MenuDisplay::showMenuLedSmoothEdit(uint8_t preset) {
  const int w = display_.width();
  const int h = display_.height();
  display_.fillScreen(TFT_BLACK);

  display_.setFont(&fonts::Font2);
  display_.setTextDatum(top_center);
  display_.setTextColor(TFT_CYAN, TFT_BLACK);
  display_.drawString("Wygladz.", w / 2, 6);

  display_.setFont(&fonts::Font4);
  display_.setTextDatum(middle_center);
  display_.setTextColor(TFT_GREEN, TFT_BLACK);
  display_.drawString(smoothPresetLabel(preset), w / 2, h / 2);

  display_.setFont(&fonts::Font0);
  display_.setTextDatum(bottom_center);
  display_.setTextColor(TFT_LIGHTGREY, TFT_BLACK);
  display_.drawString("UP/DN OK=zapis", w / 2, h - 3);
}

void MenuDisplay::showMenuTimesRoot(uint8_t sel) {
  const char* lines[] = {"0-100", "1/4 mili", "EXIT"};
  drawMenuList("Czasy", lines, 3, sel, "OK");
}

void MenuDisplay::showMenuTimesBestList(const char* title, uint8_t sel) {
  const char* lines[] = {"1: ---", "2: ---", "3: ---", "4: ---", "5: ---", "EXIT", "Zeruj"};
  drawMenuList(title, lines, 7, sel, "OK");
}

void MenuDisplay::showMenuTripRoot(uint8_t sel) {
  const char* lines[] = {"Trip 1", "Trip 2", "EXIT"};
  drawMenuList("Trip", lines, 3, sel, "OK");
}

void MenuDisplay::showMenuTripDetail(const char* title, float km, uint8_t sel) {
  static char lineKm[20];
  snprintf(lineKm, sizeof(lineKm), "%.1f km", static_cast<double>(km));
  const char* lines[] = {lineKm, "EXIT", "Zeruj"};
  drawMenuList(title, lines, 3, sel, "OK");
}

void MenuDisplay::showMenuLcdRoot(uint8_t sel, uint8_t activeTheme) {
  static char l0[18];
  static char l1[18];
  static char l2[18];
  snprintf(l0, sizeof(l0), "%sDzien", activeTheme == 0 ? "* " : "- ");
  snprintf(l1, sizeof(l1), "%sNoc", activeTheme == 1 ? "* " : "- ");
  snprintf(l2, sizeof(l2), "%sSpartan", activeTheme == 2 ? "* " : "- ");
  const char* lines[] = {l0, l1, l2, "EXIT"};
  drawMenuList("LCD", lines, 4, sel, "OK=wybor");
}

void MenuDisplay::showSt7735Menu(const AppState& state) {
  switch (state.st7735MenuScreen) {
    case St7735MenuScreen::None:
    case St7735MenuScreen::Root:
      showMenuRoot(state.menuCursor);
      break;
    case St7735MenuScreen::DiameterList:
      showMenuDiameterList(state.wheelDiameterMm, state.menuCursor);
      break;
    case St7735MenuScreen::DiameterEdit:
      showMenuDiameterEdit(state.wheelDiameterMm);
      break;
    case St7735MenuScreen::LedRoot:
      showMenuLedRoot(state.menuCursor, state.ledBarProfile);
      break;
    case St7735MenuScreen::LedSmoothList:
      showMenuLedSmoothList(state.menuCursor, state.gaugeSmoothPreset);
      break;
    case St7735MenuScreen::LedSmoothEdit:
      showMenuLedSmoothEdit(state.gaugeSmoothPreset);
      break;
    case St7735MenuScreen::TimesRoot:
      showMenuTimesRoot(state.menuCursor);
      break;
    case St7735MenuScreen::Times0100List:
      showMenuTimesBestList("0-100", state.menuCursor);
      break;
    case St7735MenuScreen::TimesQuarterList:
      showMenuTimesBestList("1/4 mil", state.menuCursor);
      break;
    case St7735MenuScreen::TripRoot:
      showMenuTripRoot(state.menuCursor);
      break;
    case St7735MenuScreen::Trip1Menu:
      showMenuTripDetail("Trip 1", state.tripKm[0], state.menuCursor);
      break;
    case St7735MenuScreen::Trip2Menu:
      showMenuTripDetail("Trip 2", state.tripKm[1], state.menuCursor);
      break;
    case St7735MenuScreen::LcdRoot:
      showMenuLcdRoot(state.menuCursor, state.lcdTheme);
      break;
  }
}

void MenuDisplay::showButtonTestLabel(uint8_t labelCode) {
  const char* text = "";
  switch (labelCode) {
    case 1:
      text = "OK";
      break;
    case 2:
      text = "UP";
      break;
    case 3:
      text = "DOWN";
      break;
    default:
      return;
  }
  const int w = display_.width();
  const int h = display_.height();
  const int cx = w / 2;
  const int cy = h / 2;
  display_.fillScreen(TFT_BLACK);
  display_.setTextDatum(middle_center);
  display_.setFont(&fonts::Font4);
  display_.setTextColor(TFT_WHITE, TFT_BLACK);
  display_.drawString(text, cx, cy);
}

void MenuDisplay::showSpeedAndRpm(int speedKmh, int rpm) {
  if (speedKmh < 0) speedKmh = 0;
  if (speedKmh > 999) speedKmh = 999;
  if (rpm < 0) rpm = 0;
  if (rpm > cfg::RPM_VALUE_MAX) rpm = cfg::RPM_VALUE_MAX;

  char speedBuf[8];
  snprintf(speedBuf, sizeof(speedBuf), "%u", static_cast<unsigned>(speedKmh));

  char rpmBuf[8];
  snprintf(rpmBuf, sizeof(rpmBuf), "%u", static_cast<unsigned>(rpm));

  const int w = display_.width();
  const int h = display_.height();
  const int cx = w / 2;
  const int rpmBandTop = 82;
  const uint32_t zone = rpmZoneFillColor(rpm);

  display_.fillScreen(TFT_BLACK);
  display_.setTextDatum(middle_center);

  display_.setFont(&fonts::Font4);
  display_.setTextColor(TFT_WHITE, TFT_BLACK);
  display_.drawString(speedBuf, cx, 44);

  display_.fillRect(0, rpmBandTop, w, h - rpmBandTop, zone);

  display_.setFont(&fonts::Font2);
  display_.setTextColor(TFT_WHITE, zone);
  display_.drawString(rpmBuf, cx, rpmBandTop + (h - rpmBandTop) / 2);
}
