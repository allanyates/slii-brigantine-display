#include "TSC2013Touch.h"
#include <Preferences.h>

namespace {

  // NVS Preferences
  constexpr char     NVS_NAMESPACE[] = "tsc2013touch";
  constexpr char     NVS_CAL_KEY[]   = "calibration";
  constexpr uint32_t NVS_CAL_MAGIC   = 0x54534331;     // "TSC1"
	
  // Register addresses (datasheet table 9)
  constexpr uint8_t REG_X1 = 0x0, REG_CFR0 = 0xC, REG_CFR1 = 0xD, REG_CFR2 = 0xE;

  // CFR0: TSC-initiated scans, 12 bit, 2 MHz ADC, 500 us panel settling,
  // 276 us precharge, 544 us sense, longer sampling.
  constexpr uint16_t CFR0 = 0xAA49;
  // CFR1: one sample set every 20 ms while touched.
  constexpr uint16_t CFR1 = 0x0005;
  // CFR2: PINTDAV = data available, median of 7 then average 3, on X, Y, Z.
  constexpr uint16_t CFR2 = 0x641C;

  // Control byte 1: X triplet, Y triplet and Z scan, 12 bit.
  constexpr uint8_t CB1_SCAN_XYZ = 0x84;
  // A scan fills registers 0-7: X1, X2, IX, Y1, Y2, IY, Z1, Z2.
  // All must be read to release PINTDAV.
  constexpr uint8_t SCAN_REGS = 8;
  constexpr uint8_t CB1_SWRESET = 0x8A, CB1_SWRESET_CLEAR = 0x88;

  struct StoredCal {
    uint32_t       magic;
    TSCCalibration cal;
  };

  // Holds the optional bus mutex for the length of one transaction.
  class BusLock {
   public:
    BusLock(SemaphoreHandle_t mutex, uint32_t timeoutMs)
        : _mutex(mutex),
          _ok(!mutex || xSemaphoreTake(mutex, pdMS_TO_TICKS(timeoutMs)) == pdTRUE) {}
    ~BusLock() {
      if (_mutex && _ok) xSemaphoreGive(_mutex);
    }
    explicit operator bool() const { return _ok; }

   private:
    SemaphoreHandle_t _mutex;
    bool _ok;
  };
}  // namespace

bool TSC2013Touch::begin(const Config &config, TwoWire &wire) {
  end();
  if (config.irqPin < 0) return false;
  _cfg = config;
  _wire = &wire;
  _gesture = TSCGesture();
  _gesture.config.longPressMs = _cfg.longPressMs;
  _gesture.config.moveTolerance = _cfg.moveTolerance;
  _gesture.config.maxGapMs = _cfg.releaseTimeoutMs;

  _calibrated = loadCalibration();
  if (!_calibrated) {
	  Serial.println("not calibrated");

    _cal = TSCCalibration::defaults(_cfg.screenWidth, _cfg.screenHeight);
  }
  
  // No pull-up or pull-down: PINTDAV is push-pull and the datasheet asks for none.
  pinMode(_cfg.irqPin, INPUT);
  if (!configure()) return false;

  _queue = xQueueCreate(8, sizeof(TSCPress));
  if (!_queue) return false;
  _stop = false;
  TaskHandle_t handle = nullptr;
  if (xTaskCreate(taskEntry, "tsc2013", _cfg.taskStack, this,
                  _cfg.taskPriority, &handle) != pdPASS) {
    end();
    return false;
  }
  _task = handle;
  attachInterruptArg(digitalPinToInterrupt(_cfg.irqPin), isr, this, FALLING);
  xTaskNotifyGive(handle);  // in case data is already waiting
  return true;
}

void TSC2013Touch::end() {
  if (_task) {
    detachInterrupt(digitalPinToInterrupt(_cfg.irqPin));
    _stop = true;
    xTaskNotifyGive(_task);
    while (_task) delay(1);
  }
  if (_queue) {
    vQueueDelete(_queue);
    _queue = nullptr;
  }
}

bool TSC2013Touch::configure() {
  if (_cfg.resetPin >= 0) {
    pinMode(_cfg.resetPin, OUTPUT);
    digitalWrite(_cfg.resetPin, LOW);
    delay(1);  // datasheet minimum is 10 us
    digitalWrite(_cfg.resetPin, HIGH);
    delay(1);
  } else {
    if (!writeControl(CB1_SWRESET) || !writeControl(CB1_SWRESET_CLEAR))
      return false;
  }

  if (!writeRegister(REG_CFR0, CFR0) || !writeRegister(REG_CFR1, CFR1) ||
      !writeRegister(REG_CFR2, CFR2))
    return false;

  // Read back to confirm a TSC2013 is really there and took the settings.
  uint16_t check[2];
  if (!readRegisters(REG_CFR1, check, 2) || (check[0] & 0x0007) != CFR1 ||
      (check[1] & 0xFC1E) != CFR2)
    return false;

  uint16_t discard[SCAN_REGS];
  readRegisters(REG_X1, discard, SCAN_REGS);
  return writeControl(CB1_SCAN_XYZ);  // arm: scans now start on touch
}

bool TSC2013Touch::writeControl(uint8_t value) {
  BusLock lock(_cfg.i2cMutex, _cfg.i2cMutexTimeoutMs);
  if (!lock) return false;
  _wire->beginTransmission(_cfg.address);
  _wire->write(value);
  return _wire->endTransmission() == 0;
}

bool TSC2013Touch::writeRegister(uint8_t reg, uint16_t value) {
  BusLock lock(_cfg.i2cMutex, _cfg.i2cMutexTimeoutMs);
  if (!lock) return false;
  _wire->beginTransmission(_cfg.address);
  _wire->write(uint8_t(reg << 3));
  _wire->write(uint8_t(value >> 8));
  _wire->write(uint8_t(value & 0xFF));
  return _wire->endTransmission() == 0;
}

bool TSC2013Touch::readRegisters(uint8_t reg, uint16_t *out, uint8_t count) {
  // One lock covers both the address write and the read.
  BusLock lock(_cfg.i2cMutex, _cfg.i2cMutexTimeoutMs);
  if (!lock) return false;
  _wire->beginTransmission(_cfg.address);
  _wire->write(uint8_t((reg << 3) | 0x01));
  if (_wire->endTransmission(false) != 0) return false;
  const size_t bytes = count * 2;
  if (_wire->requestFrom(_cfg.address, uint8_t(bytes)) != bytes) return false;
  for (uint8_t i = 0; i < count; i++) {
    uint16_t hi = _wire->read();
    uint16_t lo = _wire->read();
    out[i] = (hi << 8) | lo;
  }
  return true;
}

void IRAM_ATTR TSC2013Touch::isr(void *arg) {
  TSC2013Touch *self = static_cast<TSC2013Touch *>(arg);
  BaseType_t woken = pdFALSE;
  if (self->_task) vTaskNotifyGiveFromISR(self->_task, &woken);
  if (woken) portYIELD_FROM_ISR();
}

void TSC2013Touch::taskEntry(void *arg) {
  static_cast<TSC2013Touch *>(arg)->run();
}

void TSC2013Touch::run() {
  while (!_stop) {
    // Asleep until an interrupt. The timeouts detect lift-off, and recover
    // if an edge is ever missed. Neither causes I2C traffic by itself.
    bool busy = _gesture.active() || digitalRead(_cfg.irqPin) == LOW;
    ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(busy ? 10 : 500));
    if (_stop) break;

    // PINTDAV stays low until the data is read, so the level is reliable.
    if (digitalRead(_cfg.irqPin) == LOW) serviceData();

    // Unread data (PINTDAV low) means the bus was busy, not that the finger
    // lifted. Give up after 2 s in case the chip itself has failed.
    const uint32_t quiet = millis() - _gesture.lastSampleMs();
    if (_gesture.active() && quiet >= _cfg.releaseTimeoutMs &&
        (digitalRead(_cfg.irqPin) == HIGH || quiet >= 2000)) {
      TSCPress press;
      if (_gesture.release(press)) emit(press);
    }
  }
  _task = nullptr;
  vTaskDelete(nullptr);
}

void TSC2013Touch::serviceData() {
  uint16_t r[SCAN_REGS];
  if (!readRegisters(REG_X1, r, SCAN_REGS)) {
    _errors = _errors + 1;
    return;
  }
  // Position is the mean of the two readings per axis (registers 0/1 and 3/4).
  // IX and IY (2 and 5) measure the AUX sense resistor, not position.
  uint16_t x = ((r[0] & 0x0FFF) + (r[1] & 0x0FFF)) / 2;
  uint16_t y = ((r[3] & 0x0FFF) + (r[4] & 0x0FFF)) / 2;
  if (x == 0 || y == 0 || x == 0x0FFF || y == 0x0FFF) return;  // open circuit

  _gesture.longEnabled = !_calibrating;
  TSCPress press;
  if (_gesture.addSample(x, y, millis(), press)) emit(press);
}

void TSC2013Touch::emit(const TSCPress &press) {
  if (_cfg.callbacksFromTask && !_calibrating)
    dispatch(press);
  else
    xQueueSend(_queue, &press, 0);
}

void TSC2013Touch::dispatch(const TSCPress &press) {
  int16_t x, y;
  _cal.apply(press.rawX, press.rawY, x, y);
  Callback &cb = press.type == TSCPressType::Long ? _onLong : _onPress;
  if (cb) cb(x, y);
}

void TSC2013Touch::update() {
  if (!_queue || _calibrating) return;
  TSCPress press;
  while (xQueueReceive(_queue, &press, 0) == pdTRUE) dispatch(press);
}

bool TSC2013Touch::calibrate(DrawTarget draw, uint32_t timeoutPerPointMs) {
  // Calling this from a driver-task callback would deadlock.
  if (!_task || !draw || xTaskGetCurrentTaskHandle() == _task) return false;

  constexpr int N = 5;
  constexpr int16_t M = 30;
  const int16_t w = _cfg.screenWidth, h = _cfg.screenHeight;
  const int16_t sx[N] = {M, int16_t(w - 1 - M), int16_t(w - 1 - M), M, int16_t(w / 2)};
  const int16_t sy[N] = {M, M, int16_t(h - 1 - M), int16_t(h - 1 - M), int16_t(h / 2)};
  uint16_t rx[N], ry[N];

  _calibrating = true;
  bool ok = true;
  for (int i = 0; i < N && ok; i++) {
    draw(sx[i], sy[i], i, N);
    const uint32_t shown = millis();
    xQueueReset(_queue);
    ok = false;
    TSCPress press;
    uint32_t waited;
    while (!ok && (waited = millis() - shown) < timeoutPerPointMs) {
      if (xQueueReceive(_queue, &press,
                        pdMS_TO_TICKS(timeoutPerPointMs - waited)) == pdTRUE &&
          int32_t(press.startMs - shown) >= 0) {
        rx[i] = press.rawX;
        ry[i] = press.rawY;
        ok = true;
      }
    }
  }

  TSCCalibration result{};
  ok = ok && TSCCalibration::fit(rx, ry, sx, sy, N, 12.0f, result);
  if (ok) {
    result.width = w;
    result.height = h;
    _cal = result;
    _calibrated = true;
    saveCalibration();
  }
  xQueueReset(_queue);
  _calibrating = false;
  return ok;
}

bool TSC2013Touch::loadCalibration() {
  Preferences prefs;
  if (!prefs.begin(NVS_NAMESPACE, true)) {
Serial.println("failed to load");
  return false;
  }
  StoredCal s{};
  bool ok = prefs.getBytesLength(NVS_CAL_KEY) == sizeof(s) &&
            prefs.getBytes(NVS_CAL_KEY, &s, sizeof(s)) == sizeof(s) &&
            s.magic == NVS_CAL_MAGIC && s.cal.width == _cfg.screenWidth &&
            s.cal.height == _cfg.screenHeight;
  prefs.end();
  if (ok) _cal = s.cal;
  return ok;
}

bool TSC2013Touch::saveCalibration() {
  Preferences prefs;
  if (!prefs.begin(NVS_NAMESPACE, false)){
	  Serial.println("failed to open for save");

	  return false;
  }
  StoredCal s{NVS_CAL_MAGIC, _cal};
  bool ok = prefs.putBytes(NVS_CAL_KEY, &s, sizeof(s)) == sizeof(s);
  prefs.end();
  return ok;
}

void TSC2013Touch::clearCalibration() {
  Preferences prefs;
  if (prefs.begin(NVS_NAMESPACE, false)) {
    prefs.remove(NVS_CAL_KEY);
    prefs.end();
  }
  _calibrated = false;
  _cal = TSCCalibration::defaults(_cfg.screenWidth, _cfg.screenHeight);
}
