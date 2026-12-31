// Prints presses to Serial. No display code needed.
#include <Wire.h>
#include <TSC2013Touch.h>

// Change these to match your board.
#if CONFIG_IDF_TARGET_ESP32S3
const int PIN_SDA = 8, PIN_SCL = 9, PIN_IRQ = 4, PIN_RST = 5;
#else
const int PIN_SDA = 21, PIN_SCL = 22, PIN_IRQ = 27, PIN_RST = 26;
#endif

TSC2013Touch touch;

void setup() {
  Serial.begin(115200);
  Wire.begin(PIN_SDA, PIN_SCL, 400000);

  TSC2013Touch::Config cfg;
  cfg.irqPin = PIN_IRQ;
  cfg.resetPin = PIN_RST;

  touch.onPress([](int16_t x, int16_t y) { Serial.printf("press %d,%d\n", x, y); });
  touch.onLongPress([](int16_t x, int16_t y) { Serial.printf("LONG %d,%d\n", x, y); });

  if (!touch.begin(cfg)) Serial.println("TSC2013 not found: check wiring and address");
}

void loop() {
  touch.update();
  delay(5);
}
