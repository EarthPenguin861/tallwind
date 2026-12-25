#pragma once
#include "base.h"
// All sound is synthesised here: effects at start-up, music and wind live.
enum Sfx { S_SHOOT, S_LATCH, S_RELEASE, S_JUMP, S_LAND, S_STEP, S_HIT, S_HEAVY, S_WHOOSH, S_HURT, S_PICK, S_RING, S_DONE, S_FAIL, S_WARN, S_UI, S_ZIP, S_BEAM, S_SLAM, S_COUNT };
void audioInit();
void sfx(Sfx s, float vol = 1, float pitch = 1, float pan = 0);
void audioState(float wind, float intensity, float duck);   // each 0..1, set once a frame
void audioMix(float* stereo, int frames);                    // 44.1 kHz, called from the audio thread
extern float gMusicVol, gSfxVol;
