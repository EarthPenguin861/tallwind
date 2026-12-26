#pragma once
#include "actor.h"
// Models and surface textures are made in code by the programs in models/ when the app is built, and read from one file.
constexpr int LEVELS = 3, GRAIN = 64, SURF = 256, SURF_N = 8, NRM = 512, NRM_N = 2; // model detail: 0 close up, 1 in play, 2 far away and in shadows
struct Model { std::vector<BodyVtx> v; std::vector<uint16_t> idx; };
struct Assets { Model model[BODY_COUNT][LEVELS]; std::vector<uint8_t> grain, surf, nrm; bool read(const std::string& path); void write(const std::string& path) const; };
std::string platformAsset(const char* name);        // where the file lives on this platform
