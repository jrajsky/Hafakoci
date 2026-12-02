#pragma once
// Joy after a win: the dog and the cat from the front, each has several different moves (no jumping); celRoll() picks a new pair
// (call it at the start of an ending / scene), then the chosen clip is drawn. Frame k wraps (loop).
#include <Arduino.h>

void celRoll();
int celDogFrames();                         // number of frames of the chosen clip of the dog / cat
int celCatFrames();
void celDogDraw(int k, int bodyX, int floorY);   // frame k % count, body centre at bodyX, feet at floorY
void celCatDraw(int k, int bodyX, int floorY);
int celDogH();
int celCatH();
