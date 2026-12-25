#pragma once
#include "base.h"
// Effects are synthesised at start-up. Music and voices are Ogg files, streamed.
enum Sfx { S_SHOOT, S_LATCH, S_RELEASE, S_JUMP, S_LAND, S_STEP, S_HIT, S_HEAVY, S_WHOOSH, S_HURT, S_PICK, S_RING, S_DONE, S_FAIL, S_WARN, S_UI, S_ZIP, S_BEAM, S_SLAM, S_COUNT };
enum Tune { M_NONE, M_TITLE, M_DAY, M_NIGHT, M_FIGHT, M_CHASE, M_INSIDE, M_WARM, M_DARK, M_SAD, M_GADFLY, M_GLITCH, M_WEAVER, M_LOOM, M_CLUB, M_DAWN, M_COUNT };
enum VoiceFx { V_PLAIN = 0, V_RADIO = 1, V_TAPE = 2, V_PUBLIC = 4 };
void audioInit();
void sfx(Sfx s, float vol = 1, float pitch = 1, float pan = 0);
void audioState(float wind, float motion, float duck);        // each 0..1, set once a frame; motion brings in the drums
void music(Tune t);                                            // cross-fades; fine to call every frame
float voice(const char* who, const std::string& text, int fx = 0, float vol = 1, float pan = 0);   // cuts off whoever is talking; seconds it lasts, 0 if nobody recorded it
void voiceStop(); float voiceLevel(); bool voiced(const char* who, const std::string& text);
void audioMix(float* stereo, int frames);                      // 44.1 kHz, up to 4096 frames, called from the audio thread
extern float gMusicVol, gSfxVol, gVoiceVol; extern bool gAudioInline;   // inline: decode inside audioMix, for the playtester
