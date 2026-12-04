#pragma once
// Joy after a win: the dog and the cat each have several different moves (no jumping), plus joint clips where both are in one
// sprite; celRoll() picks a new set (call it at the start of an ending / scene), then the chosen clip is drawn. Frame k wraps (loop).
// A scene that shows both characters asks celPair(): true = draw celPairDraw() instead of celCatDraw() + celDogDraw().
#include <Arduino.h>

void celRoll();
int celDogFrames();                         // number of frames of the chosen clip of the dog / cat
int celCatFrames();
void celDogDraw(int k, int bodyX, int floorY);   // frame k % count, body centre at bodyX, feet at floorY
void celCatDraw(int k, int bodyX, int floorY);
int celDogH();
int celCatH();
bool celPair();                             // this time the two celebrate together (one joint clip)
void celPairDraw(int k, int catX, int dogX, int floorY);   // joint clip, centred between the cat's and the dog's body x

// Whole celebration scene for a game ending (Hens, Kite, Scrub; 2026-12-04): floor line + the joint clip or the cat (left) and the dog
// (right). The caller clears the buffer (or draws its own background) and calls celRoll() once when the scene starts.
constexpr int CEL_FRAME_MS = 110;           // frame step of the clips
constexpr int CEL_SCENE_MS = 3600;          // how long a game shows the scene (~2 loops of a 16-frame clip)
// bone = a game won a bone: when the two do not share a joint clip, the dog gnaws it (DOGBONE) instead of his celebration.
void celScene(int k, int floorY = 122, bool bone = false);
