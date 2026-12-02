// Recognition of scrubbing - see scrub_core.h.
#include "games/scrub/scrub_core.h"
#include <math.h>

namespace scrub {

namespace {

// --- tuning of the recognition ---
constexpr float A_GRAV = 0.02f;      // slow part (tilt): time constant 0.5 s
constexpr float A_LP = 0.5f;         // noise smoothing (rattling on the table)
constexpr float A_MOM = 0.03f;       // running moments: time constant 0.33 s
constexpr int LAG = 6;               // delay for the rotation (60 ms = a quarter period at 4 Hz)
constexpr float RMS_ON = 0.12f, RMS_OFF = 0.08f;   // strength (g) from which it counts as scrubbing (with hysteresis)
constexpr float LIN_MIN = 0.6f;      // line: lin at least this much
constexpr float ROT_MIN = 0.45f, CIRC_LIN_MAX = 0.55f;   // circling: |rot| at least / lin at most
constexpr int HOLD = 8;              // a change of the kind of motion applies only after this many samples
constexpr float LEAK = 0.97f;        // leak of the displacement integrator

float gx, gy, lx, ly, sxx, syy, sxy, cr, vx, vy, dx, dy, prevP;
float hist[LAG][2];
int hi, n, lastCross, candN;
bool primed, active;
Kind cand;
Out o;

}  // namespace

bool isLine(Kind k) { return k >= LINE_H && k <= LINE_DN; }
const Out& out() { return o; }

void reset() {
  gx = gy = lx = ly = sxx = syy = sxy = cr = vx = vy = dx = dy = prevP = 0;
  for (auto& h : hist) h[0] = h[1] = 0;
  hi = n = lastCross = candN = 0;
  primed = active = false;
  cand = NONE;
  o = Out{};
}

void sample(float x, float y) {
  if (!primed) { gx = x; gy = y; primed = true; }
  gx += A_GRAV * (x - gx); gy += A_GRAV * (y - gy);
  lx += A_LP * (x - gx - lx); ly += A_LP * (y - gy - ly);
  float ox = hist[hi][0], oy = hist[hi][1];
  hist[hi][0] = lx; hist[hi][1] = ly;
  hi = (hi + 1) % LAG;
  n++;

  sxx += A_MOM * (lx * lx - sxx); syy += A_MOM * (ly * ly - syy); sxy += A_MOM * (lx * ly - sxy);
  cr += A_MOM * (ox * ly - oy * lx - cr);
  float e = sxx + syy;
  o.rms = sqrtf(e);
  float d = sxx - syy;
  o.lin = e > 1e-6f ? sqrtf(d * d + 4 * sxy * sxy) / e : 0;
  o.rot = e > 1e-6f ? cr / e : 0;
  o.ang = 0.5f * atan2f(2 * sxy, d) * 57.29578f;

  active = o.rms > (active ? RMS_OFF : RMS_ON);
  Kind k = UNCLEAR;
  if (!active) k = NONE;
  else if (fabsf(o.rot) > ROT_MIN && o.lin < CIRC_LIN_MAX) k = CIRCLE;
  else if (o.lin > LIN_MIN) {
    float a = fabsf(o.ang);
    k = a < 22.5f ? LINE_H : a > 67.5f ? LINE_V : o.ang > 0 ? LINE_DN : LINE_UP;
  }
  if (k == cand) candN++; else { cand = k; candN = 1; }
  if (candN >= HOLD) o.kind = cand;

  // rhythm: zero crossings of the stronger component
  float p = sxx >= syy ? lx : ly;
  if (prevP < 0 && p >= 0) {
    int per = n - lastCross;
    if (per >= RATE / 10) {
      if (per <= RATE) { float hz = (float)RATE / per; o.hz = o.hz > 0 ? o.hz + 0.4f * (hz - o.hz) : hz; }
      lastCross = n;
    }
  }
  prevP = p;
  if (n - lastCross > RATE * 12 / 10 || !active) o.hz = active ? 0 : o.hz * 0.9f;

  // displacement in mm: tilting has the opposite sign to the acceleration of the box, hence the minus
  constexpr float DT = 1.0f / RATE;
  vx = (vx + lx * 9810.0f * DT) * LEAK; vy = (vy + ly * 9810.0f * DT) * LEAK;
  dx = (dx + vx * DT) * LEAK; dy = (dy + vy * DT) * LEAK;
  o.px = -dx; o.py = -dy;
}

}  // namespace scrub
