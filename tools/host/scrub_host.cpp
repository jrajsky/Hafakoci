// Test of the scrub recognition (src/games/scrub/scrub_core.cpp) on synthetic signals.
// g++ -O2 -std=c++17 -Wall -Isrc tools/host/scrub_host.cpp src/games/scrub/scrub_core.cpp -o /tmp/scrub_host && /tmp/scrub_host
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include "games/scrub/scrub_core.h"

static const char* NAMES[] = {"none", "horizontal", "vertical", "diagonal /", "diagonal \\", "circling", "unclear"};

static float noise(float a) { return a * ((rand() % 2001) / 1000.0f - 1); }

// motion: an ellipse with semi-axes ax, ay (g) rotated by rotDeg, frequency hz, noise, constant tilt; returns the share of samples with the expected kind
static bool run(const char* name, scrub::Kind want, float ax, float ay, float rotDeg, float hz, float nz, float tilt) {
  scrub::reset();
  int hist[7] = {0}, total = 0;
  float c = cosf(rotDeg / 57.3f), s = sinf(rotDeg / 57.3f), hzSum = 0;
  for (int i = 0; i < 400; i++) {
    float t = i / 100.0f, ph = 2 * M_PI * hz * t;
    float u = ax * cosf(ph), v = ay * sinf(ph);
    float amp = i < 50 ? 0 : 1;                     // the first half second at rest
    scrub::sample(tilt + amp * (u * c - v * s) + noise(nz), -tilt / 2 + amp * (u * s + v * c) + noise(nz));
    if (i >= 110) { hist[scrub::out().kind]++; total++; hzSum += scrub::out().hz; }
  }
  const scrub::Out& o = scrub::out();
  int pct = 100 * hist[want] / total;
  printf("%-28s want %-10s  %3d %%  (rms %.2f lin %.2f rot %+.2f angle %+4.0f, %.1f Hz)%s\n", name, NAMES[want], pct, o.rms, o.lin, o.rot,
         o.ang, hzSum / total, pct >= 90 ? "" : "  <-- BAD");
  return pct >= 90;
}

int main() {
  bool ok = true;
  using namespace scrub;
  ok &= run("rest with noise", NONE, 0, 0, 0, 3, 0.03f, 0.1f);
  ok &= run("horizontal 3 Hz", LINE_H, 0.5f, 0, 0, 3, 0.05f, 0);
  ok &= run("horizontal 2 Hz weak", LINE_H, 0.2f, 0, 0, 2, 0.05f, 0.2f);
  ok &= run("horizontal 5 Hz strong", LINE_H, 2.0f, 0.2f, 0, 5, 0.1f, 0);
  ok &= run("horizontal skewed by 15 deg", LINE_H, 0.5f, 0.05f, 15, 3, 0.05f, 0);
  ok &= run("vertical 3 Hz", LINE_V, 0.5f, 0, 90, 3, 0.05f, 0);
  ok &= run("vertical 1.5 Hz", LINE_V, 0.25f, 0.03f, 80, 1.5f, 0.05f, 0);
  ok &= run("diagonal \\", LINE_DN, 0.5f, 0, 45, 3, 0.05f, 0);
  ok &= run("diagonal /", LINE_UP, 0.5f, 0, -45, 3, 0.05f, 0);
  ok &= run("circling 2 Hz", CIRCLE, 0.4f, 0.4f, 0, 2, 0.05f, 0);
  ok &= run("circling 3 Hz reversed", CIRCLE, 0.5f, -0.5f, 0, 3, 0.05f, 0);
  ok &= run("circling oval 1.5:1", CIRCLE, 0.6f, 0.4f, 30, 2.5f, 0.05f, 0);
  ok &= run("circling 1.5 Hz", CIRCLE, 0.3f, 0.3f, 0, 1.5f, 0.05f, 0);
  ok &= run("narrow ellipse 4:1 = line", LINE_H, 0.6f, 0.15f, 0, 3, 0.05f, 0);
  printf(ok ? "all fine\n" : "SOMETHING FAILED\n");
  return ok ? 0 : 1;
}
