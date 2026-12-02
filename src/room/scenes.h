#pragma once
// Scenes of the main loop: story (arrival, leaving, warning, unpacking, new furniture), care (feeding, cleaning, medicine, bedtime,
// waking, tricks, walk reward, status). Uniform interface: sceneStart + sceneTick (false = finished; the finished effects
// are already written to PetState). So far drawn with the existing sprites and code-drawn props (placeholders).
#include <Arduino.h>

enum SceneId : uint8_t {
  SC_ARRIVE, SC_LEAVE, SC_WARN_ENTER, SC_UNPACK, SC_STAGEUP,
  SC_FEED_BOWL, SC_FEED_BONE, SC_CLEAN, SC_MED,
  SC_BED, SC_BED_AUTO, SC_WAKE,
  SC_TRICK0, SC_TRICK1, SC_TRICK2, SC_TRICK3,
  SC_WALK_REWARD, SC_STATUS,
  SC_REFUSE_BOWL, SC_REFUSE_BONE,          // a full dog refuses the food (grimaces)
  SC_TIRED,                                // already trained the trick today: yawns
  SC_NAP,                                  // after a game at 0 % energy: yawns, stretches, lies down (like SC_BED); then the nap
  SC_GREET, SC_GREET_NAP,                  // greeting: after a break (weaker) / after a nap (with a bonus and a find)
  SC_COUNT
};

constexpr uint32_t SCENE_MS = 70;

void sceneStart(SceneId id, uint32_t nowEpoch);
bool sceneTick(uint8_t pressed);         // step + drawing; false = end (effects written)
SceneId sceneCurrent();
