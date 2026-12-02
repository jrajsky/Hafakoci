#pragma once
// Recognition of scrubbing with the box on a table (prototype for the rework of the Myti podlahy (Scrub) game). No Arduino dependency, it also
// builds on a PC (tools/host/scrub_host.cpp). Input: acceleration in the display plane in g, screen axes like for the tilt (ACC_RIGHT /
// ACC_DOWN in pins.h), RATE samples per second. The position of the box cannot be determined, only the direction, strength and rhythm of the motion:
//  - the slow part (tilt) is subtracted, running moments Sxx, Syy, Sxy are computed from the fast part
//  - lin (0..1) = how much the motion lies on one straight line, ang = direction of that line (0 = horizontal, + = like "\", degrees)
//  - rot (-1..1) = how the acceleration vector rotates (circling; + = clockwise on the screen)
namespace scrub {

enum Kind { NONE, LINE_H, LINE_V, LINE_UP, LINE_DN, CIRCLE, UNCLEAR };   // LINE_UP = "/", LINE_DN = "\"
constexpr int RATE = 100;

struct Out {
  Kind kind;          // recognised motion (after filtering out short changes)
  float rms;          // strength of the motion (g)
  float lin, rot;     // straightness and rotation, see above
  float ang;          // direction of the line in degrees (-90..90)
  float hz;           // rhythm (back-and-forth strokes per second), 0 = unknown
  float px, py;       // estimated displacement of the box in mm (leaky double integral; only for drawing the rag)
};

void reset();
void sample(float x, float y);
const Out& out();
bool isLine(Kind k);

}  // namespace scrub
