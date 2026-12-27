// What the player wears: suits and parts for Bug-Man, hair and jacket for Alex. All of it is look only.
#pragma once
#include "game.h"
enum Wear { W_OUTFIT, W_SUIT, W_LENS, W_FEELERS, W_HAIR, W_HAIRCOL, W_JACKET, WEAR_N };
struct Shade { const char* name; V3 c; };
struct Suit { const char* name; Palette pal; };
// suit, trousers, plates, helmet, lenses, accent, dark, pale
static const Suit SUITS[] = {
    {"Workshop", {{{.27f,.28f,.33f},{.22f,.23f,.28f},{.38f,.39f,.43f},{.74f,.74f,.73f},{.78f,.05f,.05f},{.80f,.48f,.10f},{.16f,.16f,.19f},{.69f,.68f,.65f}}}},
    {"Night shift", {{{.13f,.15f,.18f},{.11f,.12f,.15f},{.26f,.29f,.31f},{.24f,.27f,.30f},{.90f,.56f,.10f},{.16f,.44f,.44f},{.09f,.09f,.11f},{.32f,.35f,.37f}}}},
    {"Moss", {{{.25f,.28f,.18f},{.21f,.23f,.17f},{.40f,.35f,.24f},{.72f,.68f,.54f},{.86f,.74f,.14f},{.62f,.34f,.18f},{.14f,.14f,.11f},{.66f,.62f,.50f}}}},
    {"Rust", {{{.30f,.21f,.17f},{.24f,.18f,.16f},{.42f,.36f,.30f},{.60f,.30f,.16f},{.20f,.74f,.72f},{.78f,.70f,.54f},{.14f,.11f,.10f},{.62f,.32f,.18f}}}},
    {"Luna", {{{.28f,.22f,.32f},{.23f,.19f,.27f},{.44f,.50f,.42f},{.68f,.80f,.62f},{.94f,.82f,.36f},{.66f,.40f,.52f},{.15f,.12f,.17f},{.66f,.77f,.62f}}}},
    {"Road crew", {{{.20f,.21f,.22f},{.17f,.18f,.19f},{.36f,.36f,.35f},{.84f,.70f,.12f},{.16f,.70f,.34f},{.84f,.84f,.80f},{.11f,.11f,.12f},{.82f,.68f,.12f}}}} };
static const Shade LENSES[] = {{"As the suit", {}}, {"Red", {.78f,.05f,.05f}}, {"Amber", {.92f,.56f,.08f}}, {"Green", {.16f,.72f,.30f}}, {"Ice", {.44f,.80f,.92f}}, {"Violet", {.58f,.26f,.86f}}};
static const Shade HAIRCOLS[] = {{"Dark brown", {.21f,.15f,.12f}}, {"Black", {.10f,.09f,.09f}}, {"Chestnut", {.33f,.19f,.12f}}, {"Copper", {.40f,.22f,.13f}}, {"Sandy", {.46f,.37f,.26f}}, {"Grey", {.50f,.50f,.50f}}, {"Teal", {.12f,.42f,.42f}}};
static const Shade JACKETS[] = {{"Grey", {.29f,.31f,.35f}}, {"Black", {.13f,.13f,.15f}}, {"Olive", {.24f,.25f,.18f}}, {"Burgundy", {.29f,.13f,.15f}}, {"Mustard", {.47f,.36f,.18f}}, {"Navy", {.12f,.15f,.22f}}};
static const char* const OUTFITS[] = {"Follows the story", "Suit", "Own clothes"}; static const char* const FEELERS[] = {"Moth", "Beetle", "None"}; static const char* const HAIRS[] = {"Swept", "Crop", "Pushed back", "Curls", "Buzz cut", "Afro", "Braids", "Bun", "Ponytail", "Shoulder-length"};
static const char* const WEAR_NAME[WEAR_N] = {"Wearing", "Suit", "Goggles", "Antennae", "Alex's hair", "Hair colour", "Jacket"};
template <class T, size_t N> constexpr int countOf(const T (&)[N]) { return int(N); }
static const int WEAR_COUNT[WEAR_N] = {countOf(OUTFITS), countOf(SUITS), countOf(LENSES), countOf(FEELERS), countOf(HAIRS), countOf(HAIRCOLS), countOf(JACKETS)};
