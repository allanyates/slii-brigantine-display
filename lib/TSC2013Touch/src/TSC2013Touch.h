#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <functional>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/semphr.h>
#include <freertos/task.h>
#include "TSC2013Calibration.h"
#include "TSC2013Gesture.h"

class TSC2013Touch {
 public:
  using Callback = std::function<void(int16_t x, int16_t y)>;
  // Draw calibration target number `index` (0-based) of `total` at x, y.
  using DrawTarget =
      std::function<void(int16_t x, int16_t y, uint8_t index, uint8_t total)>;

  struct Config {
    int      irqPin           = -1;    // PINTDAV (required)
    int      resetPin         = -1;  // RESET (recommended)
    uint8_t  address          = 0x48;
    uint16_t screenWidth      = 480;   // landscape
    uint16_t screenHeight     = 320;
    uint32_t longPressMs      = 800;
    uint16_t moveTolerance    = 200;  // raw counts, roughly 8-10 per pixel
    uint32_t releaseTimeoutMs = 70;
    // false: callbacks run inside update(), on your own task (safe for drawing).
    // true:  callbacks run on the driver task as soon as a press is detected.
    // Optional mutex shared with other users of this I2C bus. Create it with
    // xSemaphoreCreateMutex() (not the recursive kind) before begin().
    SemaphoreHandle_t i2cMutex     = nullptr;
    uint32_t     i2cMutexTimeoutMs = 100;
    bool         callbacksFromTask = false;
    uint32_t    taskStack          = 4096;
    UBaseType_t taskPriority       = 3;
  };

  // Call wire.begin() first. Loads any stored calibration.
  bool begin(const Config &config, TwoWire &wire = Wire);
  void end();

  void onPress(Callback cb) { _onPress = cb; }
  void onLongPress(Callback cb) { _onLong = cb; }

  // Delivers queued presses. Does no I2C traffic.
  void update();

  // Blocking 5-point calibration. Saves the result on success.
  bool calibrate(DrawTarget draw, uint32_t timeoutPerPointMs = 30000);
  bool isCalibrated() const { return _calibrated; }
  void clearCalibration();

  uint32_t i2cErrors() const { return _errors; }

 private:
  static void IRAM_ATTR isr(void *arg);
  static void taskEntry(void *arg);
  void run();
  void serviceData();
  void emit(const TSCPress &press);
  void dispatch(const TSCPress &press);

  bool configure();
  bool writeControl(uint8_t value);
  bool writeRegister(uint8_t reg, uint16_t value);
  bool readRegisters(uint8_t reg, uint16_t *out, uint8_t count);

  bool loadCalibration();
  bool saveCalibration();

  Config         _cfg;
  TwoWire       *_wire                = nullptr;
  TSCGesture     _gesture;
  TSCCalibration _cal{};
  
  Callback _onPress, _onLong;
  
           QueueHandle_t _queue       = nullptr;
  volatile TaskHandle_t  _task        = nullptr;
  volatile bool          _stop        = false;
  volatile bool          _calibrating = false;
           bool          _calibrated  = false;
  volatile uint32_t      _errors      = 0;
};
