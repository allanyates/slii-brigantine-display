// Affine raw-to-screen mapping with a least-squares fit.
// Handles swapped axes, mirrored axes, scale, offset, rotation and skew.
#pragma once
#include <math.h>
#include <stdint.h>

struct TSCCalibration {
  float a, b, c;  // screenX = a*rawX + b*rawY + c
  float d, e, f;  // screenY = d*rawX + e*rawY + f
  uint16_t width, height;

  // A guess for use before calibration (axes swapped, one mirrored).
  static TSCCalibration defaults(uint16_t w, uint16_t h) {
    return {0, (w - 1) / 4095.0f, 0, -(h - 1) / 4095.0f, 0, float(h - 1), w, h};
  }

  void apply(uint16_t rx, uint16_t ry, int16_t &x, int16_t &y) const {
    long px = lroundf(a * rx + b * ry + c);
    long py = lroundf(d * rx + e * ry + f);
    x = px < 0 ? 0 : (px > width - 1 ? width - 1 : px);
    y = py < 0 ? 0 : (py > height - 1 ? height - 1 : py);
  }

  // Fits n >= 3 point pairs. Fails if the raw points are nearly collinear or
  // any point ends up more than maxErrorPx from its target.
  static bool fit(const uint16_t *rx, const uint16_t *ry, const int16_t *sx,
                  const int16_t *sy, int n, float maxErrorPx,
                  TSCCalibration &out) {
    if (n < 3) return false;
    double mx = 0, my = 0, mu = 0, mv = 0;
    for (int i = 0; i < n; i++) { mx += rx[i]; my += ry[i]; mu += sx[i]; mv += sy[i]; }
    mx /= n; my /= n; mu /= n; mv /= n;
    double xx = 0, xy = 0, yy = 0, xu = 0, yu = 0, xv = 0, yv = 0;
    for (int i = 0; i < n; i++) {
      double x = rx[i] - mx, y = ry[i] - my, u = sx[i] - mu, v = sy[i] - mv;
      xx += x * x; xy += x * y; yy += y * y;
      xu += x * u; yu += y * u; xv += x * v; yv += y * v;
    }
    double det = xx * yy - xy * xy;
    if (xx <= 0 || yy <= 0 || det < 0.01 * xx * yy) return false;
    out.a = (xu * yy - yu * xy) / det;
    out.b = (yu * xx - xu * xy) / det;
    out.c = mu - out.a * mx - out.b * my;
    out.d = (xv * yy - yv * xy) / det;
    out.e = (yv * xx - xv * xy) / det;
    out.f = mv - out.d * mx - out.e * my;
    for (int i = 0; i < n; i++) {
      float ex = out.a * rx[i] + out.b * ry[i] + out.c - sx[i];
      float ey = out.d * rx[i] + out.e * ry[i] + out.f - sy[i];
      if (sqrtf(ex * ex + ey * ey) > maxErrorPx) return false;
    }
    return true;
  }
};
