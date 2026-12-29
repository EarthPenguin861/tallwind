// The gadgets as things: the one he wears on his forearm, the small plate that names it, and the row for picking another.
// Hold the direction pad left or right to open the row; a tap still steps to the next one as before.
#include "game.h"
#include "wardrobe.h"
static const V3 INK{.06f,.06f,.07f}, PAPER{.95f,.93f,.88f}, AMBER{.95f,.68f,.26f}, SLATE{.55f,.58f,.57f};
static const char* const NAMES[G_COUNT] = {"Thread bind", "Knot bomb", "Gust can", "Snap line", "Shock thread", "Gather reel", "Lift pod", "Firefly"};
static const char* const LINES[G_COUNT] = {"Ties one up", "Pulls them in, then bursts", "Blows them away", "A trip line: the first to come near is caught", "A jolt that jumps from one to the next", "Drags them into one spot", "They float helpless, then drop", "A small helper that stings for a while"};
const char* gadgetName(int i) { return NAMES[i]; }
const char* gadgetLine(int i) { return LINES[i]; }
static const float HOLD = .30f, SLIDE = .15f;   // seconds the pad is held before the row opens, and the time it takes to come in
static Palette paint(int i) { // slot 5 the body colour of each, 6 dark metal, 7 the pale or lit part
    static const V3 body[G_COUNT] = {{.86f,.60f,.20f},{.44f,.36f,.52f},{.90f,.42f,.14f},{.78f,.22f,.18f},{.20f,.46f,.82f},{.14f,.58f,.54f},{.36f,.56f,.26f},{.46f,.30f,.16f}}, pale[G_COUNT] = {{.93f,.91f,.85f},{.75f,.52f,1.f},{.80f,.82f,.80f},{.93f,.91f,.85f},{.66f,.92f,1.f},{.93f,.91f,.85f},{.66f,1.f,.56f},{.86f,1.f,.36f}};
    Palette q; for (V3& c : q.c) c = {.3f,.3f,.32f}; q.c[5] = body[i]; q.c[6] = {.24f,.25f,.29f}; q.c[7] = pale[i]; q.glow = i == G_KNOT || i == G_SHOCK || i == G_LIFT || i == G_FLY ? 1.4f : 0; return q;
}
void drawThing(int i, V3 at, float turn, float size) { // the same model, out in the world instead of on his arm
    const V3 c = V3{-.8f,0,-.6f} * .076f + V3{0,-.142f,0}; gfx.prop(BodyKind(BODY_G_BIND + i), translate(at) * euler({0, turn, 0}) * scaleM(size) * translate(-c), paint(i), at);
}
bool Game::gadgetsUsable() const { return !suitOff && !pad.remote && !noPower && !(inRoom >= 0 && alive() == 0); }   // not in a quiet room, and the Siri Remote has no button for them
bool Game::gadgetShown() const { return gadgetsUsable() && (screen == Screen::Play || screen == Screen::Switch || screen == Screen::Pause); }   // over the black jacket too: they work there
void Game::drawGadget() { // on the right forearm, whatever he is doing with it
    if (!gadgetShown()) return; const int i = screen == Screen::Switch ? swSel : gadget; Palette q = paint(i); if (charge[i] < 1) q.glow = 0;
    gfx.prop(BODY_G_STRAP, p.rig.world[J_FARM_R], q, p.rig.at(J_FARM_R)); gfx.prop(BodyKind(BODY_G_BIND + i), p.rig.world[J_FARM_R], q, p.rig.at(J_FARM_R));
}
void Game::holdSwitch(float dt) { // a tap steps when the pad is let go; a hold opens the row on the one that is worn
    if (hit(&Pad::left) || hit(&Pad::right)) { padDir = hit(&Pad::right) ? 1 : -1; padHeld = 0; }
    if (!padDir) return;
    if (pad.left || pad.right) { padHeld += dt; if (padHeld < HOLD) return; padDir = 0; if (gadgetsUsable()) { screen = Screen::Switch; swSel = gadget; swPos = float(gadget); swT = 0; sfx(S_UI); } return; }
    if (let(&Pad::left) || let(&Pad::right)) { gadget = (gadget + gadgetsOpen() + padDir) % gadgetsOpen(); sfx(S_UI); } padDir = 0;
}
void Game::stepSwitch(bool left, bool right, bool ok, bool back, float dt) { // the game stands still meanwhile
    swT += dt; const int n = gadgetsOpen(); const int was = swSel;
    if (left) swSel = std::max(0, swSel - 1); if (right) swSel = std::min(n - 1, swSel + 1); if (swSel != was) sfx(S_UI, .6f); else if (left || right) sfx(S_UI, .4f, .6f);
    swPos += (swSel - swPos) * damp(22, dt);
    if (!(ok || back || !gadgetsUsable())) return; if (ok) gadget = swSel; screen = Screen::Play; sfx(S_UI, .7f, ok ? 1.2f : .8f); p.released = false;
    heldOver |= 1u << 0 | 1u << 1 | 1u << 10 | 1u << 11 | 1u << 12; // the button that closed it does nothing else (A, B, left, right, menu)
}
static void outline(float x, float y, float w, float h, V3 c, float a, float t) { gfx.rect(x, y, w, t, c, a); gfx.rect(x, y + h - t, w, t, c, a); gfx.rect(x, y + t, t, h - 2 * t, c, a); gfx.rect(x + w - t, y + t, t, h - 2 * t, c, a); }
void Game::gadgetPlate(float x, float bottom) { // what is worn now: its picture, its name and how many are left
    const int cap = gadgetCap(gadget); const float h = 74, y = bottom - h, w = 104 + std::max(gfx.textW(30, NAMES[gadget], F_BOLD), cap * 26.f + 70) + 22;
    gfx.rect(x, y, w, h, INK, .80f); outline(x, y, w, h, SLATE, .8f, 1.5f); gfx.picture(gadget, paint(gadget), x + 46, y + h / 2, 62);
    gfx.text(x + 96, y + 33, 30, NAMES[gadget], PAPER, 1, F_BOLD);
    float bx = x + 96; for (int i = 0; i < cap; i++, bx += 26) { gfx.rect(bx, y + 46, 20, 14, SLATE, .35f); gfx.rect(bx, y + 46, 20 * sat(charge[gadget] - i), 14, charge[gadget] >= i + 1 ? AMBER : SLATE); }
    gfx.text(bx + 8, y + 60, 24, "R1", SLATE, 1, F_BOLD);
}
void Game::drawSwitch() {
    const float in = sat(swT / SLIDE), e = in * (2 - in), T = 200, STEP = 248, cy = 500 + (1 - e) * 40; const int n = gadgetsOpen();
    for (int i = 0; i < n; i++) { const float cx = 960 + (i - swPos) * STEP; if (cx < -T || cx > 1920 + T) continue; const bool on = i == swSel;
        gfx.rect(cx - T / 2, cy - T / 2, T, T, INK, (on ? .92f : .72f) * e); outline(cx - T / 2, cy - T / 2, T, T, on ? PAPER : SLATE, (on ? 1.f : .6f) * e, on ? 4.f : 1.5f);
        if (e > .5f) gfx.picture(i, paint(i), cx, cy - 6, on ? 150.f : 132.f);
        const std::string count = std::to_string(int(charge[i])); gfx.text(cx + T / 2 - 14, cy + T / 2 - 20, 38, count, charge[i] >= 1 ? PAPER : SLATE, e, F_BOLD, 2, true);
        if (charge[i] < gadgetCap(i)) gfx.rect(cx - T / 2 + 12, cy + T / 2 - 12, (T - 24) * (charge[i] - floorf(charge[i])), 4, AMBER, e); }
    for (int side : {-1, 1}) { const bool can = side < 0 ? swSel > 0 : swSel < n - 1; const float ax = 960 + side * (T / 2 + 24.f), a = (can ? 1.f : .25f) * e; gfx.quad2({ax + side * 16, cy}, {ax - side * 8, cy - 22}, {ax - side * 8, cy + 22}, {ax - side * 8, cy + 22}, PAPER, a); }
    gfx.text(960, cy + T / 2 + 92, 56, NAMES[swSel], PAPER, e, F_BOLD, 1, true);
    gfx.text(960, cy + T / 2 + 136, 30, LINES[swSel], PAPER, .9f * e, F_REG, 1, true); gfx.rect(860, cy + T / 2 + 162, 200, 1.5f, SLATE, .8f * e);
    if (in >= 1) { auto key = [](float& x, float y, const char* k, const char* what) { const float w = std::max(40.f, gfx.textW(24, k, F_BOLD) + 22); gfx.rect(x, y, w, 38, PAPER, .95f); gfx.text(x + w / 2, y + 28, 24, k, INK, 1, F_BOLD, 1); x = gfx.text(x + w + 12, y + 28, 28, what, PAPER, 1, F_REG, 0, true) + 40; };
        float w = 0; for (auto* s : {"Left / Right", "A / Cross", "B / Circle"}) w += std::max(40.f, gfx.textW(24, s, F_BOLD) + 22) + 12 + 40; for (auto* s : {"Move", "Select", "Back"}) w += gfx.textW(28, s); float x = 960 - (w - 40) / 2, y = cy + T / 2 + 190;
        key(x, y, "Left / Right", "Move"); key(x, y, "A / Cross", "Select"); key(x, y, "B / Circle", "Back"); }
}
