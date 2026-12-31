// Turns a stream of raw samples into short and long presses.
// Plain C++ with no Arduino dependencies.
#pragma once
#include <stdint.h>

enum class TSCPressType : uint8_t { Short, Long };

struct TSCPress {
  TSCPressType type;
  uint16_t rawX, rawY;
  uint32_t startMs;
};

struct TSCGestureConfig {
  uint32_t longPressMs = 800;
  uint32_t repeatGuardMs = 150;  // ignore contact this soon after the last one (bounce)
  uint16_t moveTolerance = 200;  // raw ADC counts; more movement than this cancels
  uint32_t maxGapMs = 70;        // longer gaps do not count towards a long press
};

class TSCGesture {
 public:
  TSCGestureConfig config;
  bool longEnabled = true;

  bool active() const { return _active; }
  uint32_t lastSampleMs() const { return _lastMs; }

  // Call for every sample. Returns true when a long press fires.
  bool addSample(uint16_t x, uint16_t y, uint32_t now, TSCPress &out) {
    if (!_active) begin(now);
    else if (now - _lastMs > config.maxGapMs) _stallMs += now - _lastMs;
    _lastMs = now;
    // Hold each sample back by one, so the last (lift-off) sample is never used.
    if (_hasPending) commit(_pendX, _pendY);
    _pendX = x;
    _pendY = y;
    _hasPending = true;

    if (longEnabled && !_done && !_cancelled && _n >= 3 &&
        now - _startMs - _stallMs >= config.longPressMs) {
      _done = true;
      fill(out, TSCPressType::Long);
      return true;
    }
    return false;
  }

  // Call once contact is lost. Returns true if it was a short press.
  bool release(TSCPress &out) {
    if (!_active) return false;
    _active = false;
    _hadTouch = true;
    _prevEndMs = _lastMs;
    if (_done || _cancelled || _n == 0) return false;
    if (_n == 2 && (far(_hx[0], _hx[1]) || far(_hy[0], _hy[1]))) return false;
    if (longEnabled && _lastMs - _startMs - _stallMs >= config.longPressMs) return false;
    fill(out, TSCPressType::Short);
    return true;
  }

 private:
  bool _active = false, _done = false, _cancelled = false;
  bool _hasPending = false, _hadTouch = false;
  uint32_t _startMs = 0, _lastMs = 0, _prevEndMs = 0, _stallMs = 0;
  uint32_t _sumX = 0, _sumY = 0, _used = 0, _n = 0;
  uint16_t _pendX = 0, _pendY = 0, _ax = 0, _ay = 0;
  uint16_t _hx[3] = {0}, _hy[3] = {0};
  uint8_t _outliers = 0;

  void begin(uint32_t now) {
    _active = true;
    _done = _hadTouch && (now - _prevEndMs) < config.repeatGuardMs;
    _cancelled = _hasPending = false;
    _startMs = now;
    _stallMs = 0;
    _sumX = _sumY = _used = _n = 0;
    _outliers = 0;
  }

  bool far(uint16_t a, uint16_t b) const {
    return (a > b ? a - b : b - a) > config.moveTolerance;
  }

  static uint16_t median3(uint16_t a, uint16_t b, uint16_t c) {
    if (a > b) { uint16_t t = a; a = b; b = t; }
    return c < a ? a : (c > b ? b : c);
  }

  void include(uint16_t x, uint16_t y) { _sumX += x; _sumY += y; _used++; }

  void commit(uint16_t x, uint16_t y) {
    _n++;
    if (_n <= 3) {
      _hx[_n - 1] = x;
      _hy[_n - 1] = y;
      if (_n < 3) return;
      // The median of three rejects a single noisy first-contact sample.
      _ax = median3(_hx[0], _hx[1], _hx[2]);
      _ay = median3(_hy[0], _hy[1], _hy[2]);
      uint8_t bad = 0;
      for (int i = 0; i < 3; i++) {
        if (far(_hx[i], _ax) || far(_hy[i], _ay)) bad++;
        else include(_hx[i], _hy[i]);
      }
      if (bad >= 2) _cancelled = true;
      return;
    }
    if (far(x, _ax) || far(y, _ay)) {
      if (++_outliers >= 2) _cancelled = true;  // swipe, or a second finger
    } else {
      _outliers = 0;
      include(x, y);
    }
  }

  void fill(TSCPress &p, TSCPressType type) const {
    p.type = type;
    p.startMs = _startMs;
    if (_used) {
      p.rawX = _sumX / _used;
      p.rawY = _sumY / _used;
    } else {  // fewer than three samples
      uint32_t x = 0, y = 0;
      for (uint32_t i = 0; i < _n && i < 3; i++) { x += _hx[i]; y += _hy[i]; }
      p.rawX = x / _n;
      p.rawY = y / _n;
    }
  }
};
