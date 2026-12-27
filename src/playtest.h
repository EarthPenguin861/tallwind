// One playtest for both machines: the Pi and the Apple TV play the same inputs at the same step, and their reports are compared line by line.
#pragma once
#include "roombot.h"
#include <cstdarg>
#include <functional>
namespace playtest {
using Say = std::function<void(const std::string&)>;
static constexpr float DT = 1 / 60.f;
static std::string fmt(const char* f, ...) { char s[400]; va_list a; va_start(a, f); vsnprintf(s, sizeof s, f, a); va_end(a); return s; }
static void quiet() { game.screen = Screen::Play; game.tut = 4; game.troubleT = 1e6f; game.trouble = false; game.foes.clear(); game.shots.clear(); }
static void drop(V3 at, V3 vel) { Player& p = game.p; quiet(); game.reset({}); p.pos = at; p.vel = vel; p.yaw = game.camYaw = yawOf(flat(vel)); p.move = Move::Air; p.airT = 1; p.released = true; p.chainT = 0; game.camInit = false; }
static void feel(const Say& say) { // the three things that felt wrong
    Player& p = game.p; bool ok = true; auto line = [&](const char* what, bool good, float v) { ok = ok && good; say(fmt("feel  %s  %s  %.1f", good ? "ok  " : "FAIL", what, v)); };
    { int most = 0, least = 9; for (int k = 0; k < 8; k++) { drop({PITCH * (k - 4), 90, -230}, {0, 0, 24}); int n = 0; Move was = p.move; for (int f = 0; f < 480; f++) { Pad q; q.r2 = f > 5; q.ly = 1; game.frame(q, DT); n += p.move == Move::Swing && was != Move::Swing; was = p.move; } most = std::max(most, n); least = std::min(least, n); } line("R2 held for 8 s, most threads", most == 1, most); line("R2 held for 8 s, fewest threads", least == 1, least); }
    { int bad = 0; for (int k = 0; k < 8; k++) { drop({PITCH * (k - 4), 110, -230}, {0, 0, 24}); int n = 0, asked = 0; Move was = p.move; for (int f = 0; f < 400; f++) { Pad q; q.ly = 1; int c = f % 100; q.r2 = c > 5 && c < 70; asked += c == 6; game.frame(q, DT); n += p.move == Move::Swing && was != Move::Swing; was = p.move; } if (n > asked) bad++; } line("four presses, runs with extra threads", bad == 0, bad); }
    { quiet(); V3 st{PITCH + 1, .3f, -230}; game.reset(st); p.yaw = game.camYaw = 0; for (int f = 0; f < 90; f++) { Pad q; q.ly = 1; q.r2 = true; game.frame(q, DT); } float run = len(flat(p.vel)); game.reset(st); p.yaw = game.camYaw = 0; p.vel = {0, 0, 40}; float half = 0; for (int f = 0; f < 60; f++) { Pad q; q.ly = 1; q.r2 = true; game.frame(q, DT); if (f == 29) half = len(flat(p.vel)); } line("sprint speed", run > 14 && run < 17, run); line("half a second after landing at 40", half < run + 3, half); line("one second after", len(flat(p.vel)) < run + 1, len(flat(p.vel))); }
    say(ok ? "feel  all ok" : "feel  PROBLEMS");
}
static void scenery(const Say& say) { // knocked into a wall, and thrown into each other
    Player& p = game.p; auto line = [&](const char* what, bool good, float v) { say(fmt("fight  %s  %s  %.1f", good ? "ok  " : "FAIL", what, v)); };
    quiet(); V3 st{PITCH + 1, .3f, -230}; game.reset(st); Hit w = city.ray(st + V3{0,1.2f,0}, {1,0,0}, 60); auto run = [&](int n) { for (int f = 0; f < n; f++) game.frame(Pad{}, DT); };
    if (w.box < 0) { line("found a wall", false, 0); return; }
    { V3 at{w.p.x - 4, .3f, -230}; game.spawn(FOE_GUARD, at); Foe& f = game.foes[0]; f.pos.y = .3f; f.stun = 1.5f; f.vel = {24, 3, 0}; float hp = f.hp; run(20); line("a hard knock sticks them to the wall", game.foes[0].stuck > 0, game.foes[0].stuck); line("and hurts", game.foes[0].hp < hp - 15, hp - game.foes[0].hp); run(170); line("then lets go", game.foes[0].stuck <= 0, game.foes[0].stuck); }
    { quiet(); game.reset(st); V3 at{w.p.x - 4, .3f, -230}; game.spawn(FOE_GUARD, at); Foe& f = game.foes[0]; f.stun = 1; f.vel = {5, 0, 0}; float hp = f.hp; run(40); line("a soft push does not", game.foes[0].stuck <= 0 && game.foes[0].hp == hp, hp - game.foes[0].hp); }
    { quiet(); game.reset(st + V3{0,0,-14}); game.spawn(FOE_GUARD, st); game.spawn(FOE_GUARD, st + V3{0,0,5}); Foe &a = game.foes[0], &b = game.foes[1]; a.stun = 1.5f; a.vel = {0, 3, 22}; float ha = a.hp, hb = b.hp; run(30); line("one thrown into another hurts both", game.foes[0].hp < ha && game.foes[1].hp < hb, hb - game.foes[1].hp); }
    { quiet(); game.reset(st); V3 at{w.p.x - 4, .3f, -230}; game.spawn(FOE_BRUTE, at); Foe& f = game.foes[0]; f.stun = 1.5f; f.vel = {24, 3, 0}; run(20); line("the big ones do not stick", game.foes[0].stuck <= 0, game.foes[0].stuck); }
    quiet(); game.reset(st); (void)p;
}
static void lines(const Say& say) { // a line strung from roof to roof: ride it, jump off it, catch it again
    Player& p = game.p; auto line = [&](const char* what, bool good, float v) { say(fmt("line  %s  %s  %.1f", good ? "ok  " : "FAIL", what, v)); };
    auto run = [&](int n, Pad q = Pad()) { for (int f = 0; f < n; f++) game.frame(q, DT); }; Pad y; y.y = true; Pad a; a.a = true;
    int strung = 0, arrived = 0, blocked = 0; float fast = 0, off = 0; V3 good{}; float goodYaw = 0; bool have = false;
    for (int spot = 0; spot < 9; spot++) for (int k = 0; k < 8; k++) {
        V3 at{PITCH * (spot % 3 - 1) + PITCH * .5f, 0, PITCH * (spot / 3 - 4) + PITCH * .5f}; at.y = city.floorAt(at + V3{0, 400, 0}); if (at.y < 6) continue; quiet(); game.zipLines.clear(); game.reset(at); game.camYaw = p.yaw = k * PI / 4; game.camPitch = .1f; run(14); if (!game.lineReady()) continue;
        V3 to = game.zipSpot; float yaw = game.camYaw; run(2, y); if (p.move != Move::Line) { blocked++; continue; } strung++; float top = 0; for (int f = 0; f < 720 && p.move == Move::Line; f++) { run(1); top = std::max(top, fabsf(p.lineV)); } fast = std::max(fast, top); float d = len(p.pos - to); off = std::max(off, d); if (d < 1.5f) { arrived++; if (!have || len(to - at) > 30) { have = true; good = at; goodYaw = yaw; } } }
    line("strings lines between roofs", strung >= 4, strung); line("every ride ends on the marked ledge", strung && arrived == strung, off); line("a downhill line is quick", fast > 14, fast); say(fmt("line  note  %d had something in the way", blocked)); if (!have) return;
    auto start = [&] { quiet(); game.zipLines.clear(); game.reset(good); game.camYaw = p.yaw = goodYaw; game.camPitch = .1f; run(14); run(2, y); };
    start(); run(30); run(1, a); line("jumping off keeps the speed", p.move == Move::Air && len(flat(p.vel)) > 7 && p.vel.y > 5, len(flat(p.vel)));
    start(); run(30); { V3 h = p.pos; Pad b; b.b = true; run(1, b); line("B lets go", p.move == Move::Air, 0); p.pos = h + V3{0, 2, 0}; p.vel = {0, -1, 0}; p.lineT = 0; int n = 0; while (p.move == Move::Air && n++ < 60) run(1); line("falling onto it catches it", p.move == Move::Line, n); }
    int tied = 0; for (int k = 0; k < 5; k++) { quiet(); game.reset(good); game.camYaw = p.yaw = goodYaw; game.camPitch = .1f; run(14); run(2, y); tied += p.move == Move::Line; } line("a fourth line replaces the first", tied == 5 && game.zipLines.size() == 3, float(game.zipLines.size())); game.zipLines.clear(); quiet(); game.reset({});
}
static void turns(const Say& say) { // one thread per press through hard turns, pressing again after each arc
    Player& p = game.p; for (float deg : {45.f, 90.f, 135.f, 180.f}) { int made = 0, extra = 0; float mean = 0; int n = 0; for (int k = 0; k < 8; k++) { int s = k & 1 ? 1 : -1; drop({PITCH * (k - 4), 48.f + k % 3 * 14, -230 + k * 17.f}, {0, 0, 24}); float yaw = 0; bool got = false, was = false; int th = 0, pr = 0; Move m = p.move; const int at = 100 + k % 5 * 9; for (int f = 0; f < at + 330; f++) { if (f == at) yaw = s * deg * PI / 180; float a = wrapPi(yaw - game.camYaw); Pad q; q.lx = -sinf(a); q.ly = cosf(a); q.rx = clampf(-a, -1, 1); q.r2 = f > 2 && !(p.move != Move::Swing && !p.released); pr += q.r2 && !was; was = q.r2; game.frame(q, DT); th += p.move == Move::Swing && m != Move::Swing; m = p.move; if (f > at) { mean += len(p.vel); n++; got = got || fabsf(wrapPi(yaw - yawOf(flat(p.vel)))) < .6f; } } made += got; extra += th > pr; } say(fmt("turn  %3.0f degrees: %d of 8 made it, %d with extra threads, mean speed %.0f", deg, made, extra, mean / n)); }
}
struct Pilot { // plays the city: travels, swings, fights, and searches rooms through roomBot
    Rng r{77}; float hold = 0, bestD = 1e9f, slowT = 0; bool on = false;
    Pad step(int f) {
        Player& p = game.p; Pad q; if (game.screen == Screen::Scene || game.screen == Screen::Credits) { q.a = f % 40 < 3; return q; } if (roomBot(q, f)) return q; if (game.screen != Screen::Play) { q.a = f % 40 < 3; return q; }
        int foe = -1; float fd = 1e9f; for (size_t i = 0; i < game.foes.size(); i++) if (!game.foes[i].dead) { float d = len(game.foes[i].pos - p.pos); if (d < fd) { fd = d; foe = int(i); } }
        V3 tgt = p.pos + yawDir(game.camYaw) * 50; bool have = true; if (game.hasGoal) tgt = game.goal; else if (game.courierOn) tgt = game.courierPos; else if (game.cur >= 0 && game.pathAt < int(game.path.size())) tgt = game.path[game.pathAt]; else if (foe >= 0) tgt = game.foes[foe].pos; else have = false;
        if (foe >= 0 && fd < 25 && (p.move == Move::Ground || p.move == Move::Attack || p.move == Move::Dodge || p.move == Move::Hurt || fd < 9)) { V3 d = norm(flat(game.foes[foe].pos - p.pos)); q.lx = dot(d, yawRight(game.camYaw)); q.ly = dot(d, yawDir(game.camYaw)); bool danger = false; for (Foe& k : game.foes) danger |= !k.dead && k.act && k.t > .3f && len(k.pos - p.pos) < 6; for (Shot& s : game.shots) danger |= len(s.p - p.pos) < 6 || s.wave; if (danger && r.f() < .12f) q.b = true; else if (f % 240 < 4) q.r1 = true; else if (fd < 9) q.x = f % 14 < 4; else if (f % 50 < 4) q.y = true; q.l1 = (p.focusBar >= 100 || p.hp < 50) && f % 20 < 5; if (p.move == Move::Ground && f % 90 == 0) q.a = true; return q; }
        V3 to = flat(tgt - p.pos); float dist = len(to), dy = tgt.y - p.pos.y; if (have) { float a = wrapPi(yawOf(to) - game.camYaw); q.lx = -sinf(a); q.ly = cosf(a); q.rx = clampf(-a * 1.2f, -1, 1); } else q.ly = 1;
        hold += DT; if (p.move == Move::Ground) { if (have && dist < 6 && fabsf(dy) < 3) q.lx = q.ly = 0; else if (f % 40 < 22) q.a = true; }
        else if (p.move == Move::Swing) { V3 h = norm(flat(p.vel)); on = !(dot(p.pos - p.pivot, h) / std::max(p.rope, 1.f) > .55f && p.vel.y > 3); if (!on) hold = 0; q.r2 = on; } else if (p.move == Move::Wall) { q.r2 = true; q.ly = 1; q.lx = 0; if (p.stateT > 3) q.a = f % 8 < 3; }
        else { on = p.vel.y < 1 && hold > .15f && !(have && dist < 25 && dy < 0) && p.released; q.r2 = on; }
        if (have && dist < 60 && game.zipOk && len(flat(game.zipSpot - tgt)) < 22 && fabsf(game.zipSpot.y - tgt.y) < 12 && p.move == Move::Air) q.l2 = f % 6 < 3; return q; }
};
static int story(const Say& say, int from, int to) { // every chapter in order, each started at its marker
    Player& p = game.p; int done = 0; Pilot bot; for (int ch = from; ch < to; ch++) { game.story = ch; int tries = 0, hurts = 0, f = 0; bool won = false; for (; tries < 4 && !won; tries++) { if (game.inRoom >= 0) game.leaveRoom(true); quiet(); game.frame(Pad(), DT); game.reset(game.acts[0].at); p.hp = p.maxHp; gridRoom = -1; bool begun = false; float last = p.hp; const int cap = 60 * 300; int g = 0;
            for (; g < cap; g++, f++) { Pad q; if (!begun && game.cur < 0) q.y = g % 6 < 3; else q = bot.step(g); game.frame(q, DT); begun = begun || game.cur >= 0; if (p.hp < last - .5f) hurts++; last = p.hp; if (game.story > ch) { won = true; break; } if (begun && game.cur < 0 && game.screen == Screen::Play) break; }
            if (!won) say(fmt("story chapter %d try %d stopped at stage %d: %s / %s", ch + 1, tries + 1, game.stageAt, game.objective.c_str(), game.toastSub.c_str())); if (game.cur >= 0) game.finishAct(false, "test"); }
        for (int k = 0; k < 60 * 60 && (game.screen == Screen::Credits || game.screen == Screen::Scene); k++) game.frame(bot.step(k), DT); done += won; say(fmt("story %s chapter %d %s, %d tries, %d s, %d hits", won ? "ok  " : "FAIL", ch + 1, CHAPTERS[ch].name, tries, f / 60, hurts)); if (!won) game.story = ch + 1; }
    return done;
}
static constexpr int PICS = 9;
static const char* picture(int i) { // the same view on both machines
    static const char* name[PICS] = {"street", "roof", "swing", "home", "contract", "records", "lab", "night", "line"}; Player& p = game.p; quiet(); game.lines.clear(); game.lineT = 0; if (game.inRoom >= 0) game.leaveRoom(true); game.cur = -1; gfx.timeIndex = i == 7 ? 3 : 0; auto run = [&](int n, Pad q = Pad()) { for (int k = 0; k < n; k++) game.frame(q, DT); };
    if (i == 0) { game.reset({PITCH + 13, .3f, -20}); p.yaw = game.camYaw = 0; run(40); } if (i == 1 || i == 7) { game.reset(city.landmarks[0]); game.camYaw = p.yaw = .8f; run(40); }
    if (i == 2) { drop({PITCH * -2, 90, -230}, {0, 0, 24}); Pad q; q.ly = 1; q.r2 = true; run(3); run(38, q); } if (i == 3 || i == 4) { game.enterRoom(PL_FLAT); run(30); } if (i == 4) { int k = 0; while (FINDS[k].place != PL_FLAT) k++; game.lookAt = k; game.lookT = 0; game.lookYaw = 0; game.lookPitch = .12f; game.turnedIt = false; game.screen = Screen::Look; run(60); }
    if (i == 8) for (int k = 0; k < 72 && p.move != Move::Line; k++) { int spot = k / 8; V3 at{PITCH * (spot % 3 - 1) + PITCH * .5f, 0, PITCH * (spot / 3 - 4) + PITCH * .5f}; at.y = city.floorAt(at + V3{0, 400, 0}); if (at.y < 6) continue; quiet(); game.zipLines.clear(); game.reset(at); game.camYaw = p.yaw = k % 8 * PI / 4; game.camPitch = .1f; run(14); Pad q; q.y = true; if (game.lineReady() && len(flat(game.zipSpot - at)) > 30) { run(2, q); run(50); } }
    if (i == 5) { game.enterRoom(PL_RECORDS); run(30); } if (i == 6) { game.enterRoom(PL_LAB); run(30); } game.toastT = 0; return name[i];
}
static bool tune(const Say& say, double (*clock)(), int n, int frames = 26) { // what each effect costs on this machine: fixed picture size, waiting for the chip after every frame. One line per call; false when there are no more
    static const char* what[][2] = {{"", "everything"}, {"a", "no corner shading"}, {"m", "no multisampling"}, {"am", "neither of those"}, {"x", "smoothed afterwards"}, {"xa", "same, no corners"}, {"xn", "x, no near shadows"}, {"xp", "x, plain shadows"}, {"xb", "x, no normal maps"}, {"xk", "x, no 3D noise"}, {"xf", "x, no fine noise"}, {"xt", "x, one texture copy"}, {"xh", "x, simpler people"}, {"xc", "x, no city"}, {"xapbkrt", "x, all effects off"}, {"apbkrt", "all effects off"}};
    if (n >= int(sizeof what / sizeof *what)) { gfx.setSkip(""); return false; }
    const float res = gfx.res; gfx.res = .70f; gfx.setSkip(what[n][0]); std::string line = fmt("tune %-20s", what[n][1]); for (int spot : {0, 2, 3, 5}) { picture(spot); std::vector<double> t; for (int i = 0; i < frames; i++) { double a = clock(); game.draw(); gfx.flush(); if (i >= frames / 3) t.push_back((clock() - a) * 1000); } std::sort(t.begin(), t.end()); line += fmt("  %s %5.1f", picture(spot), t[t.size() / 2]); }
    say(line + " ms"); gfx.res = res; return true;
}
}
