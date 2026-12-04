// Host preview of Letters 3D (Pismenka): g++ -O2 -std=c++17 -Isrc tools/host/road3d_host.cpp src/games/letters/road3d.cpp src/games/letters/r3d.cpp -o /tmp/road3d_host
// ./road3d_host out.bin "seg=60,x=510,gate=-1,gs=0,letters=0,fin=-1" (fin = ms when the word was completed (objects sink), seg = position of the dog, x = lateral position, gate = absolute segment of the gate, gs 0/1) ...
// -> a series of 2048 B frames (read with tools/host/road_view.py)
#include "games/letters/road3d.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <chrono>
int main(int argc, char** argv) {
  R3State st;
  r3Seed(1);
  r3Init(st);
  if (argc > 2 && !strcmp(argv[2], "events")) { int row, ob, i = 0; for (;;) { i = r3DebugEvent(i, row, ob); if (i < 0 || i > 1000) break; printf("seg %d row %d obst %d\n", i, row, ob); i++; } return 0; }
  FILE* f = fopen(argv[1], "wb");
  uint8_t buf[2048];
  bool finDone = false;
  for (int i = 2; i < argc; i++) {
    double seg = 40; int x = 0, gait = 2, ph = 0, ms = 0, yaw = 0, pitch = 0, roll = 0, lift = 0, lat = 1000000, gate = -1, gs = 0, letters = 0, dog = 1, fx = -1, fin = -1;
    char* s = strdup(argv[i]);
    for (char* t = strtok(s, ","); t; t = strtok(nullptr, ",")) {
      char k[16]; double v;
      if (sscanf(t, "%15[a-z]=%lf", k, &v) != 2) continue;
      if (!strcmp(k, "seg")) seg = v; else if (!strcmp(k, "x")) x = v; else if (!strcmp(k, "gait")) gait = v; else if (!strcmp(k, "ph")) ph = v;
      else if (!strcmp(k, "ms")) ms = v; else if (!strcmp(k, "yaw")) yaw = v; else if (!strcmp(k, "pitch")) pitch = v; else if (!strcmp(k, "roll")) roll = v;
      else if (!strcmp(k, "lift")) lift = v; else if (!strcmp(k, "lat")) lat = v; else if (!strcmp(k, "gate")) gate = v; else if (!strcmp(k, "gs")) gs = v;
      else if (!strcmp(k, "letters")) letters = v; else if (!strcmp(k, "dog")) dog = v; else if (!strcmp(k, "fx")) fx = v; else if (!strcmp(k, "fin")) fin = v;
    }
    free(s);
    st.pos = (int32_t)(seg * R3_POS_SEG);
    st.playerX = x;
    R3View v{};
    v.ms = ms; v.gateSeg = gate; v.gateStyle = gs;
    (void)yaw; (void)pitch; (void)roll; (void)lift; (void)lat; (void)gait; (void)ph; (void)dog; (void)fx;
    r3Spawn(st, (uint8_t)letters);
    if (fin >= 0 && !finDone) { r3ClearAhead(st, 90, (uint32_t)fin); finDone = true; }   // word complete at ms = fin: the objects sink
    auto t0 = std::chrono::steady_clock::now();
    r3Render(buf, st, v);
    double us = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t0).count();
    fprintf(stderr, "frame %d: seg=%.0f faces=%d host %.0f us\n", i - 2, seg, r3d::lastFaces(), us);
    fwrite(buf, 1, 2048, f);
  }
  fclose(f);
}
