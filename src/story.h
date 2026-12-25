#pragma once
#include "render.h"
#include "rooms.h"
enum Cast { C_ALEX, C_PRIYA, C_DEZ, C_SAM, C_JUNIE, C_VOSS, C_WEAVER, C_GADFLY, C_GLITCH };
enum StageKind { ST_GO, ST_FIGHT, ST_RINGS, ST_CHASE, ST_STREET, ST_TOWER, ST_BOSS,
    ST_LOSE,    // a fight Alex cannot win
    ST_LATE,    // a rescue he cannot reach in time
    ST_ROOM,    // go inside a place, search it, answer its question
    ST_TRAIL,   // follow a black filament from roof to roof
    ST_SCENE,   // a short scene in the middle of a chapter
    ST_FALL };  // the drop from the tower with no power
struct Beat { Cast who; const char* text; int shot; bool radio = false; };          // shot 0 wide, 1 on the speaker, 2 low angle
// foes: g sentry, r gunner, s shield, d drone, b brute, n Loom anchor; bosses: G Gadfly, X Glitch's walker, W the Weaver
// b: 1 on a fight means it happens outside again
struct Stage { StageKind kind; const char* goal; const char* foes; float a, b, limit; std::vector<Beat> talk = {}; };
struct Chapter { const char* name; int tod; V2 spot; std::vector<Beat> open; std::vector<Stage> stages; std::vector<Beat> close; };
extern const std::vector<Chapter> CHAPTERS; extern const std::vector<Beat> PROLOGUE; extern const char* const CAST_NAME[]; extern const Palette CAST_PAL[]; extern const Palette HERO_PAL;
constexpr int CH_SUIT = 2, CH_FILAMENTS = 3, CH_LOOM = 14;                          // when the suit, the black filaments and the Loom appear
struct Landmark { const char* name; const char* text; }; constexpr int LANDMARK_N = 8; extern const Landmark LANDMARKS[];
struct Upgrade { const char* name; const char* text; }; extern const char* const TRACKS[3]; extern const Upgrade UPGRADES[3][3];
