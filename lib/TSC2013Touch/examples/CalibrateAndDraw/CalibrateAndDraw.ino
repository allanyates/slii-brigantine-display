// Adafruit 2050 (HX8357D, 480x320). Calibrates on first run, then draws a dot
// for a press. A long press starts calibration again.
#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_HX8357.h>
#include <TSC2013Touch.h>

// Change these to match your board.
#if CONFIG_IDF_TARGET_ESP32S3
const int PIN_SDA = 8, PIN_SCL = 9, PIN_IRQ = 4, PIN_RST = 5;
const int TFT_CS = 10, TFT_DC = 14;
#else
const int PIN_SDA = 21, PIN_SCL = 22, PIN_IRQ = 27, PIN_RST = 26;
const int TFT_CS = 15, TFT_DC = 33;
#endif

Adafruit_HX8357 tft(TFT_CS, TFT_DC, -1);
TSC2013Touch touch;
bool wantCalibration = false;

void drawTarget(int16_t x, int16_t y, uint8_t i, uint8_t total) {
  tft.fillScreen(HX8357_BLACK);
  tft.drawFastHLine(x - 12, y, 25, HX8357_WHITE);
  tft.drawFastVLine(x, y - 12, 25, HX8357_WHITE);
  tft.drawCircle(x, y, 6, HX8357_RED);
  tft.setCursor(150, 100);
  tft.printf("Touch the cross %u/%u", i + 1, total);
}

void showReady(const char *message) {
  tft.fillScreen(HX8357_BLACK);
  tft.setCursor(10, 150);
  tft.print(message);
}

void runCalibration() {
  bool ok = touch.calibrate(drawTarget);
  showReady(ok ? "Calibrated" : "Failed: hold to retry");
}

void setup() {
  Serial.begin(115200);
  tft.begin();
  tft.setRotation(1);  // landscape
  tft.setTextSize(2);
  tft.setTextColor(HX8357_WHITE);

  Wire.begin(PIN_SDA, PIN_SCL, 400000);
  TSC2013Touch::Config cfg;
  cfg.irqPin = PIN_IRQ;
  cfg.resetPin = PIN_RST;
  cfg.screenWidth = tft.width();
  cfg.screenHeight = tft.height();

  if (!touch.begin(cfg)) {
    showReady("TSC2013 not found");
    while (true) delay(1000);
  }
  touch.onPress([](int16_t x, int16_t y) { tft.fillCircle(x, y, 4, HX8357_GREEN); });
  touch.onLongPress([](int16_t, int16_t) { wantCalibration = true; });

  if (touch.isCalibrated()) showReady("Press to draw, hold to recalibrate");
  else runCalibration();
}

void loop() {
  touch.update();
  if (wantCalibration) {
    wantCalibration = false;
    runCalibration();
  }
  delay(5);
}
