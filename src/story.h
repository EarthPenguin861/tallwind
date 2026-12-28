#pragma once
#include "render.h"
#include "rooms.h"
enum Cast { C_ALEX, C_PRIYA, C_DEZ, C_SAM, C_JUNIE, C_VOSS, C_WEAVER, C_GADFLY, C_GLITCH, C_PARK, C_HALE, C_ILSE, C_TESS };
enum StageKind { ST_GO, ST_FIGHT, ST_RINGS, ST_CHASE, ST_STREET, ST_TOWER, ST_BOSS,
    ST_LOSE,    // a fight Alex cannot win
    ST_LATE,    // a rescue he cannot reach in time
    ST_CHANGE,  // go inside and put the suit on
    ST_ENTER,   // only go inside
    ST_ROOM,    // go inside a place and work something out from one or two things in it
    ST_TRAIL,   // follow a black filament from roof to roof
    ST_SCENE,   // a short scene in the middle of a chapter
    ST_MARK,    // get to a landmark; a: which one
    ST_HANG,    // hang up a: so many of them
    ST_CHOICE,  // something only the player can decide; a: which choice
    ST_FALL,
    ST_HUNT,    // cross the city without the searchlights finding him; a, b: how far and which way
    ST_SNEAK,   // get to a place past Sentries who have not seen him; a: which place
    ST_TAIL,    // follow a van unseen; a: blocks at least
    ST_RUNAWAY, // stop a truck without brakes; a: threads it takes
    ST_CARRY,   // bring something over the roofs without shaking it; foes "I": it is Ilse
    ST_RESCUE,  // a: people in trouble at once, b: how many may be lost
    // Things to do in a building, see indoors.cpp. a: which place
    ST_DROP,    // in through the skylight
    ST_HIDE,    // somebody comes in: stay out of sight until they have said what they came to say
    ST_CREEP,   // get to the thing past guards who have not seen him
    ST_MINGLE,  // cross a room full of people who might know his face
    ST_COAX,    // get close to somebody frightened, slowly
    ST_RIG,     // a few jobs in order, against the clock
    ST_GAME,    // beat Glitch's machine: repeat what it shows
    ST_TRAY,    // walk in with the tea and do not spill it
    ST_SWEEP,   // an alarm that sees whatever moves: stand still while it is red
    ST_WIRES,   // threads across the room that must not be touched
    ST_FREEZE,  // in and out of a freezer, from one warm spot to the next
    ST_ESCAPE,  // the place locks itself: pull the release, then run for the door
    ST_GUARD,   // hold a place for a while; a: seconds, b: 1 outside, at the door of the next place
   };
struct Beat { Cast who; const char* text; int shot; bool radio = false; int pick = 0; };   // shot 0 wide, 1 on the speaker, 2 low angle; pick: only said after that choice, see picked()
// foes: g sentry, r gunner, s shield, d drone, b brute, n Loom anchor; bosses: G Gadfly, X Glitch's walker, W the Weaver
// b: 1 on a fight means it happens outside again
struct Stage { StageKind kind; const char* goal; const char* foes; float a, b, limit; std::vector<Beat> talk = {}; int pick = 0; const char* eased = nullptr; };   // eased: who turns up instead after that choice
// A choice and an option are written as one number: 32 is choice 3, option 2.
struct Choice { const char *ask, *opt[3], *sub[3], *after[3]; int dflt; }; constexpr int CHOICE_N = 9; /* the eighth is not asked: 71 the people at the memorial were saved, 72 they were taken */ constexpr float CHOICE_TIME = 15; /* after that it is decided without you: option 3 of two, or any of three */ extern const Choice CHOICES[CHOICE_N];
struct Chapter { const char* name; int tod; V2 spot; std::vector<Beat> open; std::vector<Stage> stages; std::vector<Beat> close; };
struct Case { int after; Chapter c; }; extern const std::vector<Case> CASES; // side cases, open once that many chapters are done
extern const std::vector<Chapter> CHAPTERS; extern const std::vector<Beat> PROLOGUE; extern const char* const CAST_NAME[]; extern const Palette CAST_PAL[]; extern const Palette HERO_PAL;
constexpr int CH_SUIT = 2, CH_FILAMENTS = 4, CH_LOOM = 24;                          // when the suit, the black filaments and the Loom appear
struct Landmark { const char* name; const char* text; }; constexpr int LANDMARK_N = 8; extern const Landmark LANDMARKS[];
struct Upgrade { const char* name; const char* text; }; extern const char* const TRACKS[3]; extern const Upgrade UPGRADES[3][3];
