# TSC2013Touch

Press and long press detection for the TI TSC2013-Q1 on ESP32 and ESP32-S3.

## Install
Arduino IDE: Sketch > Include Library > Add .ZIP Library. Requires the ESP32
Arduino core (built against 3.1.3). The display example also needs
Adafruit HX8357, Adafruit GFX and Adafruit BusIO.

## Use
    Wire.begin(SDA, SCL, 400000);
    TSC2013Touch::Config cfg;
    cfg.irqPin = 27;
    cfg.resetPin = 26;
    touch.onPress([](int16_t x, int16_t y) { /* ... */ });
    touch.onLongPress([](int16_t x, int16_t y) { /* ... */ });
    touch.begin(cfg);      // then call touch.update() in loop()

## Sharing the I2C bus
    SemaphoreHandle_t i2cMutex = xSemaphoreCreateMutex();
    cfg.i2cMutex = i2cMutex;
    cfg.i2cMutexTimeoutMs = 100;   // optional, 100 is the default

The library takes the mutex around each I2C transaction and releases it before
any callback, so callbacks may take it too. Every other user of the bus must
take the same mutex. Do not call `begin()` while holding it. Keep holds short:
while the bus is busy, presses are delayed, and a very brief tap can be lost.
If the mutex times out, `i2cErrors()` increments and the read is retried.

## Behaviour
- A short press fires on lift-off (after the 70 ms release timeout).
- A long press fires once, while still held, after `longPressMs` (800 ms).
- Moving more than `moveTolerance` cancels the press (swipes, second finger).
  Two fingers landing together and held still read as one point between them.
- The driver task sleeps until PINTDAV falls. It also wakes twice a second to
  check the pin level, without any I2C traffic.
- By default callbacks run inside `update()`. Set `callbacksFromTask` to run
  them on the driver task instead; then guard shared SPI/display access, and
  keep them short.

## Calibration
`calibrate()` shows five targets through your draw function, fits an affine
transform (so swapped or mirrored axes are handled) and stores it in NVS.
It returns false on a timeout or if a point is more than 12 px off.
Before calibration the coordinates are only a guess. Recalibrate if you change
the screen rotation by 180 degrees.

## Hardware notes
- PINTDAV: plain input, no pull-up or pull-down.
- Fit I2C pull-ups somewhere on the bus.
- Put 0.1 uF close to SNSVDD/VREF and to I/OVDD.
- A supply glitch can lock up or reset the chip. Call `begin()` again (with
  `resetPin` wired) if touch stops responding.
- For the Adafruit 2050 in SPI mode, set the IM jumpers as Adafruit describes.

## Status
Compiled for ESP32 and ESP32-S3. Gesture and calibration logic tested on a PC.
Not yet tested on real hardware.
