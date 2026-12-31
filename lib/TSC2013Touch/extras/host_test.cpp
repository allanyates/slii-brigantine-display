#include <cassert>
#include <cstdio>
#include <cstdlib>
#include "TSC2013Gesture.h"
#include "TSC2013Calibration.h"

// Feeds samples every 20 ms; returns 0 none, 1 short, 2 long.
template <class F>
int play(TSCGesture &g, uint32_t &t, int count, F pos, TSCPress &out) {
  int result = 0, fired = 0;
  for (int i = 0; i < count; i++, t += 20) {
    uint16_t x, y; pos(i, x, y);
    if (g.addSample(x, y, t, out)) { result = 2; fired++; }
  }
  TSCPress p;
  if (g.release(p)) { out = p; result = 1; fired++; }
  assert(fired <= 1);
  t += 500;
  return result;
}

int main() {
  TSCGesture g; TSCPress p; uint32_t t = 1000;
  auto still = [](int i, uint16_t &x, uint16_t &y) { x = 1000 + i % 3 * 10; y = 2000; };
  assert(play(g, t, 6, still, p) == 1 && abs(p.rawX - 1010) <= 10 && p.rawY == 2000);
  assert(play(g, t, 2, still, p) == 1);                 // briefest tap
  assert(play(g, t, 1, still, p) == 0);                 // single glitch
  assert(play(g, t, 80, still, p) == 2);                // long, fires once
  auto swipe = [](int i, uint16_t &x, uint16_t &y) { x = 500 + i * 150; y = 2000; };
  assert(play(g, t, 10, swipe, p) == 0);
  assert(play(g, t, 80, swipe, p) == 0);
  auto noisyFirst = [](int i, uint16_t &x, uint16_t &y) { x = i ? 1500 : 3000; y = 1500; };
  assert(play(g, t, 8, noisyFirst, p) == 1 && p.rawX == 1500);
  auto noisyLast = [](int i, uint16_t &x, uint16_t &y) { x = i == 7 ? 100 : 1500; y = 1500; };
  assert(play(g, t, 8, noisyLast, p) == 1 && p.rawX == 1500);
  auto secondFinger = [](int i, uint16_t &x, uint16_t &y) { x = i < 6 ? 1000 : 2500; y = 1500; };
  assert(play(g, t, 12, secondFinger, p) == 0);
  g.longEnabled = false;                                // calibration mode
  assert(play(g, t, 80, still, p) == 1);
  g.longEnabled = true;
  assert(play(g, t, 6, still, p) == 1);
  t -= 450;                                             // bounce 70 ms after lift
  assert(play(g, t, 4, still, p) == 0);

  // A tap whose last data is read 1 s late (bus busy) must not become a long press.
  t += 1000;
  for (int i = 0; i < 4; i++, t += 20) assert(!g.addSample(1000, 2000, t, p));
  t += 1000;
  assert(!g.addSample(1000, 2000, t, p));
  assert(g.release(p) && p.type == TSCPressType::Short);

  // Calibration: swapped and mirrored axes must be recovered.
  const int16_t sx[5] = {30, 449, 449, 30, 240}, sy[5] = {30, 30, 289, 289, 160};
  uint16_t rx[5], ry[5];
  for (int i = 0; i < 5; i++) { rx[i] = 3900 - sy[i] * 11; ry[i] = 250 + sx[i] * 7; }
  TSCCalibration c{};
  assert(TSCCalibration::fit(rx, ry, sx, sy, 5, 12, c));
  c.width = 480; c.height = 320;
  int16_t x, y;
  c.apply(3900 - 100 * 11, 250 + 200 * 7, x, y);
  assert(x == 200 && y == 100);
  ry[4] += 400;                                         // one bad touch
  assert(!TSCCalibration::fit(rx, ry, sx, sy, 5, 12, c));
  for (int i = 0; i < 5; i++) rx[i] = ry[i] = 1000 + i * 200;
  assert(!TSCCalibration::fit(rx, ry, sx, sy, 5, 12, c));  // collinear
  puts("all tests passed");
}
