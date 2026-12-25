#pragma once
#include "render.h"
enum Cast { C_WREN, C_ODILE, C_INES, C_TOMAS, C_MARROW };
enum StageKind { ST_GO, ST_FIGHT, ST_RINGS, ST_CHASE, ST_STREET, ST_CRANE, ST_TOWER, ST_BOSS };
struct Beat { Cast who; const char* text; int shot; bool radio = false; };          // shot 0 wide, 1 on the speaker, 2 low angle
struct Stage { StageKind kind; const char* goal; const char* foes; float a, b, limit; }; // foes: g guard, r gunner, s shield, d drone, b brute
struct Chapter { const char* name; int tod; V2 spot; std::vector<Beat> open; std::vector<Stage> stages; std::vector<Beat> close; };
extern const std::vector<Chapter> CHAPTERS; extern const char* const CAST_NAME[]; extern const Palette CAST_PAL[];
struct Landmark { const char* name; const char* text; }; constexpr int LANDMARK_N = 8; extern const Landmark LANDMARKS[];
