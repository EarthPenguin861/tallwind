// Things to do inside a building, one kind for each chapter that goes in: past guards, out of sight, through a crowd, against the clock.
// None of them asks for a number of things. What lies around in a room can be looked at, and never has to be.
#include "game.h"
#include <algorithm>
#include <cmath>
#include <cstring>

static const V3 AMBER{.95f,.62f,.20f}, RUST{.86f,.30f,.16f}, PAPER{.95f,.93f,.88f}, SILK{.97f,.93f,.80f}, INK{.06f,.06f,.07f}, MINT{.45f,.85f,.62f}, VIOLET{.66f,.46f,.95f}, FROST{.75f,.90f,1.f};
struct Line { const char *who, *text; };
// One thing to do in a room. find: it happens at that find, otherwise at x, z. verb: null when standing there is enough.
// work: seconds beside it; look: he picks the find up and reads it; opens: the room's locked part opens; said: what he says when it is done
struct Task { StageKind kind; int place; const char* find; float x, y, z; const char *label, *verb, *goal; float work; bool look, opens; Line said; };
static const Task TASKS[] = {
    {ST_CREEP, PL_DEPOT, nullptr, 9.2f,1,-6.2f, "Cage switch", "Turn it off", "Get to the switch for the cage without being seen", 0, false, true, {}},
    {ST_CREEP, PL_DEPOT, "Regulator", 0,0,0, "Regulator", "Take it", "The cage is open. Get what you came for", 0, true, false, {}},
    {ST_CREEP, PL_HOLDING, "Guard's coat", 0,0,0, "Guard's coat", "Check the pockets", "Get the lift key out of the guard's coat", 0, true, false, {}},
    {ST_CREEP, PL_HOLDING, nullptr, 6.1f,1,0, "Lift gate", "Unlock it", "Cross to the lift without waking anybody", 0, false, true, {}},
    {ST_MINGLE, PL_COLLEGE, "Memorial photo", 0,0,0, "Your photo", "Have a look", "See who they think you are", 0, true, false, {}},
    {ST_MINGLE, PL_COLLEGE, "Memorial cake", 0,0,0, "Memorial cake", "Take a slice", "There is cake", 0, true, false, {}},
    {ST_MINGLE, PL_COLLEGE, nullptr, 1.6f,0,-.6f, "", nullptr, "Find a quiet corner. Keep your distance", 0, false, false, {}},
    {ST_RIG, PL_CLUB, "Speaker cable", 0,0,0, "Speaker cable", "Pull it out", "Pull the cable the speakers hang on", 3, false, false, {"Alex", "Oh, you're in here too."}},
    {ST_RIG, PL_CLUB, "Sound book", 0,0,0, "Mixing desk", "Cut the hum", "Cut the hum at the mixing desk", 3, false, false, {"Alex", "Louder when people talk. Not when they play."}},
    {ST_RIG, PL_CLUB, "Free speaker", 0,0,0, "Free speaker", "Take it apart", "Take the speaker by the stage apart", 4, false, false, {"Alex", "Turn a speaker round and it's a microphone. Apex has put one in every room in the city."}},
    {ST_RIG, PL_OFFICE, "Speech", 0,0,0, "His computer", "Copy the plans", "Copy the Loom's plans from his desk", 8, false, false, {"Alex", "The three places people run to. He tied up those first."}},
    {ST_RIG, PL_OFFICE, nullptr, 6.2f,1,.2f, "Wall safe", "Force it, quietly", "Get the wall safe open", 4, false, true, {}},
    {ST_RIG, PL_OFFICE, "Emergency order", 0,0,0, "Emergency order", "Take it", "See what he keeps in there", 0, true, false, {}},
    {ST_GAME, PL_DEN, "Lift controls", 0,0,0, "Glitch's machine", "Play it", "Everything here is locked behind one game", 0, false, false, {}},
    {ST_GAME, PL_DEN, "Unsent message", 0,0,0, "Glitch's phone", "Lift the cushion", "A phone is buzzing under the cushion", 0, true, false, {}},
    {ST_TRAY, PL_RECORDS, "Tea order", 0,0,0, "Tea tray", "Pick it up", "Take the tea. Nobody stops the tea", 0, false, false, {}},
    {ST_TRAY, PL_RECORDS, "Applicant ledger", 0,0,0, "Front desk", "Leave one here", "One for the guard at the desk. Don't spill", 0, false, false, {}},
    {ST_TRAY, PL_RECORDS, nullptr, 0,1,4.9f, "Strongbox desk", "Put it down", "The rest go to the back. Don't spill", 0, false, true, {}},
    {ST_TRAY, PL_RECORDS, "Intake list", 0,0,0, "Intake list", "Take it", "Quick, while they're drinking", 0, true, false, {}},
    {ST_SWEEP, PL_LOCKUP, "Photo by the bed", 0,0,0, "Photo by the bed", "Have a look", "See who he keeps a photo of. Stand still on red", 0, true, true, {}},
    {ST_SWEEP, PL_LOCKUP, "Old voicemail", 0,0,0, "Old voicemail", "Play it", "Something in the locker is blinking. Stand still on red", 0, true, false, {}},
    {ST_WIRES, PL_WORKSHOP, "Wall of photographs", 0,0,0, "Wall of photographs", "Look closer", "Somebody has covered a whole wall. Mind the threads", 0, true, false, {}},
    {ST_WIRES, PL_WORKSHOP, "The chair", 0,0,0, "The chair", "Look closer", "Cross to the chair without touching a thread", 0, true, false, {}},
    {ST_FREEZE, PL_COLD, "Frozen gloves", 0,0,0, "Third tank", "Scrape the ice off", "See what's in the tank. Warm up outside when you need to", 13, false, false, {}},
    {ST_FREEZE, PL_COLD, "Night log", 0,0,0, "Night log", "Take it", "The guard wrote it all down. It's at the back", 0, true, false, {}},
    {ST_ESCAPE, PL_LAB, nullptr, 7.5f,1,-1.0f, "Door release", "Pull it", "It's locking itself. Pull the door release", .8f, false, true, {}},
    {ST_ESCAPE, PL_LAB, "Your file", 0,0,0, "Your file", "Grab it", "The steel cabinet's open. Grab your file", 0, true, false, {}},
    {ST_ESCAPE, PL_LAB, nullptr, -6.6f,1,-4.6f, "Way out", "Get out", "Run for the door", 0, false, false, {}},
};
static const Task* taskOf(StageKind k, int place, int n) { for (const Task& t : TASKS) if (t.kind == k && t.place == place && n-- == 0) return &t; return nullptr; }
static int findAt(int place, const char* name) { for (size_t i = 0; i < FINDS.size(); i++) if (FINDS[i].place == place && !strcmp(FINDS[i].name, name)) return int(i); return 0; }
static V3 inside(int place, float x, float y, float z) { return rooms.r[place].o + V3{x, y, z}; }
static V3 taskAt(const Task& t) { return t.find ? FINDS[size_t(findAt(t.place, t.find))].at : inside(t.place, t.x, t.y, t.z); }
static bool freeAt(V3 q, float r = .42f) { bool ok = true; city.near(q + V3{-r,.35f,-r}, q + V3{r,1.6f,r}, [&](const Box&, int) { ok = false; }); return ok; }
static const V3 EYE{.2f, 2.9f, .9f};      // where the lock-up's alarm looks from
static constexpr float CYCLE = 5.2f, LOOKS = 3.3f, WARNS = 2.6f;   // away, about to turn, and looking until the end

bool Game::isJob(StageKind k) { return k >= ST_DROP && k <= ST_GUARD; }
int Game::placeOf(const Stage& s) { return s.kind == ST_ROOM || s.kind == ST_CHANGE || s.kind == ST_ENTER || (isJob(s.kind) && s.kind != ST_GUARD) ? int(s.a) : -1; }
int Game::aheadPlace() const { const auto& all = book(cur).stages; for (size_t i = size_t(stageAt) + 1; i < all.size(); i++) if (placeOf(all[i]) >= 0) return placeOf(all[i]); return -1; }
bool Game::hushed() const { const Stage* s = stageNow(); if (!s || !isJob(s->kind) || s->kind == ST_GUARD) return false; for (const Foe& f : foes) if (!f.dead && !f.calm) return false; return true; } // nobody has noticed: no fighting music
void Game::freshRooms(const Chapter& c, bool all) { // a chapter from the top: its questions are open again, whatever an older save had done in there
    for (const Stage& s : c.stages) { const int pl = placeOf(s); if (pl < 0 || s.kind == ST_CHANGE || s.kind == ST_ENTER || (!all && s.kind != ST_ROOM)) continue; solved[size_t(pl)] = unlocked[size_t(pl)] = 0; for (size_t f = 0; f < FINDS.size(); f++) if (FINDS[f].place == pl && (all || FINDS[f].need)) found[f] = 0; }
}
static V3 skylight(int place) { // the roof nearest to its street door
    const V3 d = city.doors[size_t(place)].at; V3 best = d; float bd = 1e9f; for (V3 q : city.perches) { float l = len(flat(q - d)); if (q.y > d.y + 6 && l < bd) { bd = l; best = q; } } return best;
}
V3 Game::dropSpot(int place) const { return place == PL_DEPOT ? inside(place, -6.f, 0, 4.4f) : inside(place, 0, 0, 1.f); }
void Game::openRoom(int place) { if (unlocked[size_t(place)]) return; unlocked[size_t(place)] = 1; rooms.setLock(place, true); sfx(S_LATCH, 1, .5f); saveDirty = true; }

// ---- Starting a step, and starting it again
void Game::enterJob(const Stage& s, V3) {
    job = Job(); limit = 0; if (s.kind == ST_DROP) { goal = skylight(int(s.a)); hasGoal = true; } else if (const int pl = placeOf(s); pl >= 0 && inRoom != pl) { goal = city.doors[size_t(pl)].at; hasGoal = true; }
}
void Game::guardAt(int place, std::vector<V3> beat) { // a guard with a round to walk, who has noticed nothing
    for (V3& q : beat) q = inside(place, q.x, 0, q.z); spawn(FOE_GUARD, beat[0]); Foe& f = foes.back(); f.pos = f.home = beat[0]; f.beat = beat[beat.size() > 1]; f.calm = true; f.leg = false; f.yaw = yawOf(flat(f.beat - f.pos)); f.volley = int(job.beats.size()); job.beats.push_back(beat); job.leg.push_back(beat.size() > 1);
}
void Game::beginJob(const Stage& s) { // in the room now
    const int pl = inRoom; job.on = true; job.from = p.pos; job.from.y = pl >= 0 ? rooms.r[pl].o.y : p.pos.y; job.last = {}; limit = s.limit; timer = 0; hasGoal = false; objective = s.goal; if (s.kind != ST_GUARD) { foes.clear(); shots.clear(); }
    switch (s.kind) {
    case ST_CREEP: if (pl == PL_DEPOT) { guardAt(pl, {{4.1f,0,-1.2f}, {4.1f,0,4.4f}, {-1.4f,0,4.4f}, {-1.4f,0,-1.2f}}); if (tries < 3) guardAt(pl, {{8.8f,0,-1.6f}, {1.f,0,-4.6f}}); /* after three tries one of them is on his break */ if (!tries) say("Alex", "Two guards, one cage, no plan. My best kind of evening."); }
        else { guardAt(pl, {{4.6f,0,-2.f}, {4.6f,0,2.2f}, {-5.2f,0,2.2f}, {-5.2f,0,-2.f}}); guardAt(pl, {{5.6f,0,-2.6f}, {-1.f,0,-2.6f}}); } break;
    case ST_HIDE: { limit = 11; const bool tram = pl == PL_TRAM; const V3 hint = tram ? V3{-5.5f,0,1.4f} : V3{1.2f,0,2.6f}; job.beats = tram ? std::vector<std::vector<V3>>{{{-6.6f,0,-3.4f}, {2.f,0,-2.6f}}, {{-6.0f,0,-3.0f}, {3.4f,0,-1.8f}}} : std::vector<std::vector<V3>>{{{-2.7f,0,-2.2f}, {1.2f,0,-1.8f}}, {{-2.0f,0,-2.3f}, {2.7f,0,-1.2f}}};
        float bd = 1e9f; job.hide = inside(pl, hint.x, 0, hint.z); for (int pass = 0; pass < 2 && bd > 1e8f; pass++) for (float x = -3.6f; x <= 3.6f; x += .15f) for (float z = -3.6f; z <= 3.6f; z += .15f) { const V3 q = inside(pl, hint.x + x, 0, hint.z + z); const float l = x * x + z * z; if (l >= bd || !freeAt(q, pass ? .56f : .44f)) continue; bool seen_ = false; for (const auto& b : job.beats) for (int k = 0; k <= 6; k++) { const V3 m = mix3(b[0], b[1], k / 6.f), look = norm(b[1] - b[0]), d = norm(flat(q - inside(pl, m.x, 0, m.z))); if (pass && fabsf(dot(d, look)) < .74f) continue; /* nowhere better: off to one side, on the way in and on the way out */ seen_ |= city.sees(inside(pl, m.x, 1.55f, m.z), q + V3{0,.75f,0}); } if (!seen_) { bd = l; job.hide = q; } }
        say("Alex", "Keys in the door. Somebody's coming. Down, down, down."); break; }
    case ST_COAX: openRoom(pl); say("Alex", "Hello? I'm a friend. I know how that sounds."); break;
    case ST_TRAY: for (int i = 0; i < 3; i++) { static const V3 WALK[3][2] = {{{-6.4f,0,-.4f}, {6.4f,0,-.4f}}, {{2.f,0,3.2f}, {2.f,0,-3.6f}}, {{-5.f,0,4.5f}, {5.f,0,4.5f}}}; addExtra(i & 1 ? -2 : -1, inside(pl, WALK[i][0].x, 0, WALK[i][0].z), 0); job.beats.push_back({WALK[i][0], WALK[i][1]}); job.leg.push_back(1); } break;
    case ST_WIRES: { static const float W[][6] = {{-3.f,1.10f,-5.7f, -3.f,1.10f,-1.3f}, {-.9f,1.25f,.2f, -.9f,1.15f,-3.3f}, {1.3f,1.10f,-4.6f, 1.3f,1.25f,-1.1f}, {-1.4f,1.15f,1.f, 1.1f,1.10f,1.f}, {1.9f,.34f,-.2f, 5.2f,.34f,.1f}, {3.3f,1.20f,4.2f, 6.8f,1.15f,1.9f}}; for (const auto& w : W) job.wires.push_back({inside(pl, w[0], w[1], w[2]), inside(pl, w[3], w[4], w[5])}); say("Alex", "Threads, everywhere. If I touch one, the Weaver knows I'm here."); break; }
    case ST_SWEEP: job.s = 0; say("Alex", "An alarm with one red eye. It only sees things that move. I can do 'not move'."); break;
    case ST_FREEZE: openRoom(pl); say("Alex", "In, look, out again before my fingers drop off. Easy."); break;
    case ST_ESCAPE: say("Alex", "The doors are locking. Of course the doors are locking."); sfx(S_WARN, .9f, .6f); break;
    case ST_GUARD: goal = s.b > .5f ? p.pos : inside(pl, 5.0f, 0, 0); job.next = 0; for (int i = 0; i < 2; i++) sendFoe(s); if (s.b > .5f) say("Alex", "Nobody's going in there. That's somebody's home."); break;
    default: break;
    }
}
void Game::sendFoe(const Stage& s) { // the next one of the step's list, in through the door or in off the street
    const char* list = s.eased && picked(s.pick) ? s.eased : s.foes; const char one[2] = {list[size_t(job.next++) % strlen(list)], 0};
    if (inRoom >= 0) { squad(one, p.pos); Foe& f = foes.back(); const Room& k = rooms.r[inRoom]; f.to = k.spawns[size_t(job.next) % k.spawns.size()]; f.to.y = f.pos.y; f.coming = true; f.wait = .3f + .8f * (job.next & 1); f.pos = k.door - yawDir(k.inYaw) * 1.5f + V3{0, f.to.y - k.o.y, 0}; f.yaw = k.inYaw; f.vel = {}; f.rig.pos = f.pos; return; }
    V3 at = goal; for (int i = 0; i < 12; i++) { V3 q = goal + yawDir(job.next * 2.4f + i * .52f) * 11; q.y = city.floorAt(goal + flat(q - goal) + V3{0,.6f,0}); if (fabsf(q.y - goal.y) < .5f && freeAt(q)) { at = q; break; } } squad(one, at);
}
void Game::retryJob(const char* why) { // the same step again, from where it began
    note(why, "Try that part again"); sfx(S_FAIL, .8f); gfx.flash = .6f; gfx.flashCol = {.02f,.02f,.05f}; foes.clear(); shots.clear(); clearDevices(); lines.clear(); lineT = 0; extras.clear(); const V3 back = job.on ? job.from : setFrom; p.hp = p.maxHp; tries++; suitBack(); reset(back); lastSafe = p.pos; if (inRoom >= 0) { camYaw = p.yaw = rooms.r[inRoom].inYaw; camDist = 2.4f; } enterStage();
}

// ---- Every frame
void Game::openLook(int i) { lookAt = i; const V2 h = held(FINDS[size_t(i)].thing); lookYaw = h.x; lookPitch = h.y; lookT = 0; flipIt = false; turnedIt = !FINDS[size_t(i)].back; screen = Screen::Look; tapeOf(i); p.vel = {}; sfx(FINDS[size_t(i)].verb ? S_LATCH : S_UI, .8f, .7f); }
bool Game::walkRounds() { // true once one of them has noticed
    bool saw = false; for (Foe& f : foes) { if (f.dead) continue; if (!f.calm) { saw = true; continue; } const size_t r = size_t(f.volley); if (r >= job.beats.size()) continue; if (f.leg) { f.leg = false; job.leg[r] = (job.leg[r] + 1) % int(job.beats[r].size()); f.wait = 1.6f; } f.beat = job.beats[r][size_t(job.leg[r])]; } return saw;
}
bool Game::stepTasks(StageKind kind, int place, bool press, float dt) { // the things to do here, one after the other; true when there are none left
    const Task* t = taskOf(kind, place, job.step); if (!t) return true; const V3 at = taskAt(*t); const float d = len(flat(at - p.pos)); goal = at; hasGoal = true; objective = t->goal; job.spots.clear(); auto done = [&] { if (t->opens) openRoom(place); if (t->said.text) say(t->said.who, t->said.text); job.step++; job.work = 0; job.busy = job.looking = false; job.s = 0; hasGoal = false; addXp(20); return !taskOf(kind, place, job.step); };
    job.s += dt; if (job.looking) return done(); if (!t->verb) return d < 1.1f ? done() : false;
    if (job.busy) { if (d > 2.1f) job.busy = false; else { const float was = job.work; job.work += dt; if (int(was * 1.6f) != int(job.work * 1.6f)) sfx(S_UI, .4f, .7f + .04f * float(int(job.work * 5) % 7)); if (job.work >= t->work) { sfx(S_LATCH, .8f); return done(); } } return false; }
    job.spots.push_back({at, t->label, job.work > 0 ? "Carry on" : t->verb}); if (!press) return false;
    if (t->look) { openLook(findAt(place, t->find)); job.looking = true; return false; } if (t->work > 0) { job.busy = true; p.vel = {}; return false; } sfx(S_LATCH, .8f); return done();
}
bool Game::stepJob(const Stage& s, float dt) {
    const int pl = placeOf(s); const bool press = job.press; job.press = false; job.t += dt; job.barName = nullptr;
    if (p.move == Move::Down && p.stateT > 1.6f) { retryJob("You went down."); return false; }
    if (s.kind == ST_DROP) { if (inRoom == pl) return p.move == Move::Ground; objective = s.goal; const bool up = p.move == Move::Ground && len(p.pos - goal) < 9; job.spots.clear(); if (up) job.spots.push_back({goal, "Skylight", "Drop in"}); if (press && up) goThrough(pl); return false; }
    if (s.kind == ST_ESCAPE && inRoom < 0 && job.on) return true;
    if (pl >= 0 && inRoom != pl) { goal = city.doors[size_t(pl)].at; hasGoal = true; objective = s.goal; return false; }
    if (!job.on) { beginJob(s); return false; } const Room* k = inRoom >= 0 ? &rooms.r[inRoom] : nullptr; const float speed = len(flat(p.vel));
    if (limit > 0 && timer > limit && s.kind != ST_HIDE) { retryJob(s.kind == ST_ESCAPE ? "You were locked in." : "Too slow."); return false; }
    if (s.kind != ST_GUARD && s.kind != ST_HIDE && k && walkRounds()) { retryJob("They saw you."); return false; }
    switch (s.kind) {
    case ST_CREEP: { job.barName = "Noticed"; job.bar = 0; for (const Foe& f : foes) if (f.calm && !f.dead) job.bar = std::max(job.bar, f.alert); return stepTasks(s.kind, pl, press, dt); }
    case ST_HIDE: {
        const float off = len(flat(job.hide - p.pos)); job.spots.clear(); if (job.step == 0) { objective = "Get out of sight"; goal = job.hide + V3{0,.4f,0}; hasGoal = true; if (off < 1.0f && !p.crouch) job.spots.push_back({job.hide, "Behind here", "Get down"}); if (press && off < 1.4f) { p.crouch = true; if (placeOf(s) == PL_LETTINGS) camYaw = yawOf(V3{1,0,-.3f}); /* along the desk, not into the window */ } if (off < 1.4f && p.crouch) { job.hold += dt; const V3 in = flat(job.hide - p.pos) * std::min(1.f, dt * 7); p.pos += in; /* right in behind it */ } if (job.hold > 1.0f || timer > limit) { limit = 0; hasGoal = false; job.step = 1; job.s = 0; auto rounds = job.beats; job.beats.clear(); for (auto& b : rounds) guardAt(pl, b); foes.back().wait = .8f; sfx(S_LATCH, 1, .6f); } return false; }
        job.barName = "Noticed"; job.bar = 0; for (const Foe& f : foes) { if (!f.dead && !f.calm) { retryJob("They saw you."); return false; } job.bar = std::max(job.bar, f.alert); } if (foes.empty()) { return lineT <= 0 && lines.empty(); } job.s += dt; objective = "Stay down, and listen"; bool there = true; for (Foe& f : foes) { const V3 to = job.beats[size_t(f.volley)][job.step < 3 ? 1 : 0]; f.beat = to; if (f.leg) { f.leg = false; f.wait = .3f; } const bool here = len(flat(to - f.pos)) < .5f; if (here) f.wait = std::max(f.wait, .3f); there = there && here; }
        if (job.step == 1 && (there || job.s > 9)) { job.step = 2; job.s = 0; lines.clear(); lineT = 0; if (pl == PL_TRAM) { say("Someone", "Forty-two singles, and no returns. Who makes them buy a ticket?"); say("Sentry", "Head office. It's the ten past three again tonight. Stop eleven."); say("Someone", "There isn't a stop eleven."); say("Sentry", "Right under the tower, nine floors down. You didn't hear it from me."); } else { say("Sentry", "Pell Street, Canal Street, Copper Row. Northgate wants all of it empty by the end of the month."); say("Someone", "Who's Northgate?"); say("Sentry", "A letterbox in the lobby of our own tower. Is the rent in the box?"); say("Someone", "Eleven hundred, and his book with every name in it. He's left it open again. Come on, the van's outside."); } }
        else if (job.step == 2 && job.s > 1 && lineT <= 0 && lines.empty()) { job.step = 3; job.s = 0; for (Foe& f : foes) f.wait = 0; } else if (job.step == 3 && (there || job.s > 9)) { foes.clear(); sfx(S_LATCH, 1, .5f); openRoom(pl); p.crouch = false; if (pl == PL_TRAM) say("Alex", "There's an eleventh stop that isn't on any map. It's nine floors down."); else say("Alex", "Apex isn't renting this city out. It's emptying it."); addXp(40); } return false; }
    case ST_MINGLE: { // the closer, the longer and the faster, the more they look
        job.barName = "Recognised"; float up = -.22f; for (size_t i = 0; i < extras.size(); i++) { Extra& e = extras[i]; if (e.who >= 0) continue; const float d = len(flat(e.pos - p.pos)); if (d < 2.2f) up = std::max(up, (2.2f - d) * .55f + (speed > 2.7f ? .12f : 0)); if (i >= 5 && e.way.empty() && e.wait < -1.5f) { const bool a = i & 1; const float z = a ? -.2f : -3.35f; e.way = {inside(pl, e.pos.x - k->o.x < 0 ? 3.f : -5.4f, 0, z)}; e.wait = 1.2f; } } job.bar = clampf(job.bar + up * dt, 0, 1); if (job.bar >= 1) { retryJob("Somebody knew your face."); return false; } return stepTasks(s.kind, pl, press, dt); }
    case ST_COAX: { const V3 kidAt = palAt; const float d = len(flat(kidAt - p.pos)); goal = kidAt + V3{0,1.2f,0}; hasGoal = true; job.barName = "Trust"; objective = speed > 2.4f && d < 4.5f ? "Slowly. You're scaring her" : s.goal; const bool near_ = d < 4.2f && city.sees(p.pos + V3{0,.8f,0}, kidAt + V3{0,.7f,0}); if (near_) job.bar = clampf(job.bar + dt * (speed > 2.4f ? -.45f : p.crouch ? .34f : .20f), 0, 1); if (near_ && !(job.said & 1) && job.t > 3 && lineT <= 0) { job.said |= 1; say("Alex", "Forty-two people went down that hole. The filament goes with them."); } return job.bar >= 1 && d < 2.6f && lineT <= 0 && lines.empty(); }
    case ST_RIG: if (stepTasks(s.kind, pl, press, dt)) { limit = 0; if (lineT > 0 || !lines.empty()) { hasGoal = false; return false; } return true; } return false;
    case ST_GAME: { const Task* t = taskOf(s.kind, pl, job.step); if (job.step == 0) { const V3 at = taskAt(*t); goal = at; hasGoal = true; objective = t->goal; job.spots = {{at, t->label, t->verb}}; if (job.round >= 3) { job.step = 1; job.s = 0; job.spots.clear(); addXp(40); say("Alex", "Nobody runs a tram's worth of power to an empty roof."); return false; } if (press) { screen = Screen::Cabinet; lookT = 0; job.showing = true; job.seq.clear(); p.vel = {}; sfx(S_RING, .6f, .7f); } return false; } if (lineT > 0 && !job.looking) { objective = t->goal; return false; } return stepTasks(s.kind, pl, press, dt); }
    case ST_TRAY: {
        if (job.step == 1 || job.step == 2) { job.barName = "Spilt"; job.last = mix3(job.last, p.vel, damp(5, dt)); const float jerk = len(flat(p.vel - job.last)); float up = std::max(0.f, speed - 2.35f) * .42f + std::max(0.f, jerk - 1.5f) * .22f - .02f; job.hint = std::max(0.f, job.hint - dt); for (const Extra& e : extras) if (len(flat(e.pos - p.pos)) < .72f && job.hint <= 0) { job.hint = 1.5f; job.bar += .3f; sfx(S_WARN, .4f, 1.4f); if (!(job.said & 1)) { job.said |= 1; say("Alex", "Sorry. Tea coming through. I definitely work here."); } } job.bar = clampf(job.bar + up * dt, 0, 1); if (job.bar >= 1) { retryJob("The tea is on the floor."); return false; } }
        for (size_t i = 0; i < extras.size() && i < job.beats.size(); i++) { Extra& e = extras[i]; if (e.way.empty()) { job.leg[i] = !job.leg[i]; const V3 q = job.beats[i][size_t(job.leg[i])]; e.way = {inside(pl, q.x, 0, q.z)}; e.wait = 1.4f; } } return stepTasks(s.kind, pl, press, dt); }
    case ST_SWEEP: { job.barName = "Alarm"; job.eye = fmodf(job.eye + dt, CYCLE); const float e = job.eye; if (e >= WARNS && e - dt < WARNS) sfx(S_WARN, .35f, 1.5f); if (e >= LOOKS && e - dt < LOOKS) sfx(S_BEAM, .5f, 1.3f); const bool seesHim = e > LOOKS + .15f && city.sees(inside(pl, EYE.x, EYE.y, EYE.z), p.pos + V3{0, p.crouch ? .75f : 1.2f, 0}); job.bar = clampf(job.bar + (seesHim && speed > .45f ? 1.9f : -.25f) * dt, 0, 1); if (job.bar >= 1) { retryJob("The alarm saw you move."); return false; } return stepTasks(s.kind, pl, press, dt); }
    case ST_WIRES: { job.barName = "Humming"; bool touch = false; const float feet = p.pos.y - k->o.y, tall = p.crouch ? 1.0f : 1.7f; for (size_t i = 0; i < job.wires.size(); i++) { V3 a, b; wireAt(int(i), a, b); const V3 d = flat(b - a), m = flat(p.pos - a); const float t = clampf(dot(m, d) / std::max(dot(d, d), .01f), 0, 1), y = mixf(a.y, b.y, t) - k->o.y; touch |= len(m - d * t) < .30f && y > feet + .06f && y < feet + tall; } if (touch && !job.busyWire) sfx(S_RING, .7f, .45f); job.busyWire = touch; job.bar = clampf(job.bar + (touch ? 2.2f : -.3f) * dt, 0, 1); if (job.bar >= 1) { retryJob("The Weaver felt that."); return false; } return stepTasks(s.kind, pl, press, dt); }
    case ST_FREEZE: { job.barName = "Cold"; const bool in = p.pos.x - k->o.x > 2.75f, heater = len(flat(p.pos - inside(pl, -8.f, 0, -1.2f))) < 2.4f; job.bar = clampf(job.bar + (in ? .09f : heater ? -.5f : -.24f) * dt, 0, 1); if (job.bar > .7f && !(job.said & 1)) { job.said |= 1; note("Too cold", "Go out and warm up. The ice stays scraped"); } if (job.bar >= 1) { retryJob("You froze."); return false; } return stepTasks(s.kind, pl, press, dt); }
    case ST_ESCAPE: { if (int(job.t * 1.1f) != int((job.t - dt) * 1.1f)) { sfx(S_WARN, .35f, .7f); gfx.flash = .22f; gfx.flashCol = {.55f,.06f,.04f}; } const Task* t = taskOf(s.kind, pl, job.step + 1); if (!t && press) { goThrough(-1); return false; } stepTasks(s.kind, pl, press && t, dt); return false; }
    case ST_GUARD: {
        const float d = len(flat(p.pos - goal)); const bool near_ = d < (inRoom >= 0 ? 13.f : 17.f), over = job.hold >= s.a * (s.eased && picked(s.pick) ? .7f : 1.f); if (d > 90) { retryJob("You left them to it."); return false; } if (near_) job.hold += dt; const float whole = s.a * (s.eased && picked(s.pick) ? .7f : 1.f); objective = near_ ? std::string(s.goal) + ": " + std::to_string(int(100 * std::min(1.f, job.hold / whole))) + "%" : "Get back there"; hasGoal = !near_; if (!over && alive() < 2 && whole - job.hold > 5 && (job.s += dt) > 1.1f) { job.s = 0; sendFoe(s); }
        if (over) { for (Foe& f : foes) if (!f.dead) { f.dead = true; f.deadT = 5; } shots.clear(); hasGoal = false; sfx(S_DONE, .8f); addXp(60); return true; } return false; }
    default: return true;
    }
}
void Game::wireAt(int i, V3& a, V3& b) const { const V3 way{sinf(time * .7f + i * 1.9f) * .10f, 0, cosf(time * .6f + i * 2.3f) * .10f}; a = job.wires[size_t(i)].first; b = job.wires[size_t(i)].second + way; }

// ---- Glitch's machine: it shows a row of arrows, he gives them back; three rows, each longer
void Game::stepCabinet(bool up, bool dn, bool lf, bool rt, bool back, float dt) {
    if (back && lookT > .3f) { screen = Screen::Play; job.seq.clear(); return; } if (job.round >= 3) { if (lookT > 1.4f) { screen = Screen::Play; p.released = false; p.charge = 0; } return; }
    if (job.seq.empty()) { const int n = 3 + job.round; for (int i = 0; i < n; i++) { char c; do c = "UDLR"[rng.i(4)]; while (i > 1 && job.seq[size_t(i) - 1] == c && job.seq[size_t(i) - 2] == c); job.seq += c; } job.showing = true; job.at = 0; job.s = -.7f; }
    if (job.showing) { const int was = int(job.s / .62f); job.s += dt; if (job.s >= 0 && (int(job.s / .62f) != was || job.s - dt < 0) && int(job.s / .62f) < int(job.seq.size())) sfx(S_RING, .6f, toneOf(job.seq[size_t(job.s / .62f)])); if (job.s > .62f * job.seq.size()) { job.showing = false; job.at = 0; job.s = 0; } return; }
    job.s += dt; if (job.wrong > 0) { if ((job.wrong -= dt) <= 0) job.seq.clear(); return; } const char c = up ? 'U' : dn ? 'D' : lf ? 'L' : rt ? 'R' : 0; if (!c) return; job.pressed = c; job.s = 0; sfx(S_RING, .7f, toneOf(c)); if (job.seq[size_t(job.at)] != c) { job.wrong = 1.1f; sfx(S_FAIL, .6f); return; } if (++job.at < int(job.seq.size())) return; job.round++; job.seq.clear(); lookT = 0; sfx(S_DONE, .7f, 1 + job.round * .1f);
}
float Game::toneOf(char c) { return c == 'U' ? 1.5f : c == 'D' ? .75f : c == 'L' ? 1.f : 1.25f; }
void Game::drawCabinet() {
    const float in = sat(lookT / .18f + (job.round || !job.seq.empty())); gfx.rect(480, 150, 960, 780, INK, .95f * in); gfx.rect(480, 150, 960, 4, AMBER, in); gfx.text(540, 236, 46, "Copycat", PAPER, in, F_BOLD); gfx.text(540, 284, 28, "Glitch's own. It locks the whole flat.", PAPER, .75f * in); for (int i = 0; i < 3; i++) gfx.rect(1240 + i * 48.f, 208, 36, 14, i < job.round ? MINT : V3{.24f,.25f,.27f}, in);
    const char lit = job.round >= 3 ? 0 : job.showing ? (job.s >= 0 && fmodf(job.s, .62f) < .46f && int(job.s / .62f) < int(job.seq.size()) ? job.seq[size_t(job.s / .62f)] : 0) : job.s < .22f ? job.pressed : 0;
    static const struct { char c; float x, y, ux, uy; } PADS[] = {{'U',960,430,0,-1}, {'D',960,690,0,1}, {'L',830,560,-1,0}, {'R',1090,560,1,0}}; for (const auto& a : PADS) { const bool on = a.c == lit; const V3 c = on ? (job.wrong > 0 ? RUST : AMBER) : V3{.22f,.23f,.26f}; gfx.rect(a.x - 58, a.y - 58, 116, 116, c, in); const V3 t = on ? INK : V3{.55f,.56f,.58f}; const V2 tip{a.x + a.ux * 30, a.y + a.uy * 30}, l{a.x - a.ux * 20 - a.uy * 30, a.y - a.uy * 20 + a.ux * 30}, r{a.x - a.ux * 20 + a.uy * 30, a.y - a.uy * 20 - a.ux * 30}; gfx.quad2(tip, l, r, tip, t, in); }
    gfx.text(960, 830, 32, job.round >= 3 ? "Unlocked." : job.wrong > 0 ? "Not quite. Once more." : job.showing ? "Watch" : "Your turn", PAPER, in, F_BOLD, 1); gfx.text(960, 886, 26, pad.remote ? "Swipe the same way back. Menu to stop" : "Press the same way back. B to stop", PAPER, .75f * in, F_REG, 1);
}

// ---- What it looks like
void Game::drawJob() { // solid things: the tea tray in his hands
    if (!inStage(ST_TRAY) || job.step < 1 || job.step > 2 || screen != Screen::Play) return; const V3 f = yawDir(p.yaw), r = yawRight(p.yaw), at = p.pos + f * .40f + V3{0,1.02f,0}; const float t = sinf(time * 9) * .02f * sat(job.bar * 1.5f); gfx.thing(T_PLATE, translate(at) * euler({t, p.yaw, 0}) * scaleM(1.5f), gfx.roomLight); for (int i = 0; i < 3; i++) gfx.thing(T_MUG, translate(at + r * ((i - 1) * .12f) + f * (i == 1 ? .06f : -.03f) + V3{0,.03f,0}) * euler({t, p.yaw + i, 0}), gfx.roomLight);
}
void Game::drawJobFx() {
    const Stage* s = stageNow(); if (!s || leaving || (!isJob(s->kind) && s->kind != ST_ROOM)) return;
    if (s->kind == ST_DROP && inRoom < 0) { const V3 c = goal + V3{0,.07f,0}; for (int i = 0; i < 4; i++) { const V3 u = yawDir(i * PI / 2 + PI / 4) * 1.5f, v = yawDir((i + 1) * PI / 2 + PI / 4) * 1.5f; gfx.triFx(c, c + u, c + v, {1.f,.84f,.52f}, .55f); gfx.ribbon(c + u, c + v, .07f, .07f, INK, 1, 1); } gfx.ribbon(c + yawDir(PI / 4) * 1.5f, c - yawDir(PI / 4) * 1.5f, .04f, .04f, INK, 1, 1); return; }
    if (inRoom < 0) return; const V3 o = rooms.r[inRoom].o;
    if (s->kind == ST_HIDE && job.step == 0 && job.on) gfx.ringFx(job.hide + V3{0,.04f,0}, {0,1,0}, .55f + .04f * sinf(time * 4), .05f, AMBER, 1);
    if (s->kind == ST_ROOM) for (const Spot& q : job.spots) if (!strcmp(q.verb, "Stand here")) gfx.ringFx(V3{q.at.x, o.y + .04f, q.at.z}, {0,1,0}, .42f, .045f, PAPER, .8f);
    if (s->kind == ST_WIRES) for (size_t i = 0; i < job.wires.size(); i++) { V3 a, b; wireAt(int(i), a, b); const V3 c = job.busyWire ? mix3(VIOLET, PAPER, .5f + .5f * sinf(time * 40)) : VIOLET; V3 q = a; for (int k = 1; k <= 6; k++) { V3 r = mix3(a, b, k / 6.f); r.y -= sinf(k / 6.f * PI) * .03f; gfx.ribbon(q, r, .022f, .022f, INK, .9f, .9f); gfx.ribbon(q, r, .012f, .012f, c, .95f, .95f, true); q = r; } const float top = o.y + rooms.r[inRoom].size.y - .05f; for (V3 e : {a, b}) { gfx.ribbon(e, {e.x, top, e.z}, .010f, .010f, INK, .7f, .5f); gfx.sprite(e, .05f, c, .9f, true); } for (float x : {.25f, .75f}) { const V3 m = mix3(a, b, x); gfx.ringFx({m.x, o.y + .03f, m.z}, {0,1,0}, .10f, .02f, VIOLET, .35f); } }
    if (s->kind == ST_SWEEP && job.on) { const V3 e = inside(PL_LOCKUP, EYE.x, EYE.y, EYE.z); const bool red = job.eye > LOOKS, warn_ = job.eye > WARNS; const V3 c = red ? RUST : warn_ ? AMBER : MINT; gfx.sprite(e, .10f, INK, 1); gfx.sprite(e, red ? .30f : .16f, c, .95f, true); if (red) for (int i = 0; i < 12; i++) { const V3 u = yawDir(i * PI / 6 + time * .4f), v = yawDir((i + 1) * PI / 6 + time * .4f); gfx.triFx(e, {o.x + EYE.x + u.x * 4.2f, o.y + .05f, o.z + EYE.z + u.z * 3.4f}, {o.x + EYE.x + v.x * 4.2f, o.y + .05f, o.z + EYE.z + v.z * 3.4f}, RUST, .07f); } }
    if (s->kind == ST_FREEZE && job.on) { Rng g{91}; for (int i = 0; i < 26; i++) { const float x = g.f(3.2f, 8.f), z = g.f(-5.f, 3.f), y = fmodf(g.f(0, 2) + time * .07f, 2.2f); gfx.sprite(o + V3{x + sinf(time * .4f + i) * .3f, y, z}, .30f + .22f * g.f(), FROST, .055f, true); } const V3 h = inside(PL_COLD, -8.1f, .5f, -1.2f); gfx.sprite(h, .8f, {1.f,.46f,.16f}, .22f + .04f * sinf(time * 5), true); if (job.bar > .3f) for (int i = 0; i < 3; i++) { const float t = fmodf(time * .5f + i * .33f, 1); gfx.sprite(p.pos + V3{0,1.55f,0} + yawDir(p.yaw) * (.2f + t * .4f) + V3{0, t * .2f, 0}, .05f + t * .14f, FROST, .3f * (1 - t) * job.bar, true); } }
}
void Game::jobHud() {
    const Stage* s = stageNow(); if (!s || !isJob(s->kind) || leaving || fetching || !job.on) return; const bool rm = pad.remote; const float X = 112; const Task* t = placeOf(*s) >= 0 ? taskOf(s->kind, placeOf(*s), job.step) : nullptr;
    if (job.barName) { const float y = limit > 0 ? 196.f : 152.f, v = job.bar; const bool good = s->kind == ST_COAX; gfx.rect(X - 3, y - 3, 306, 18, INK, .72f); gfx.rect(X, y, 300 * sat(v), 12, good ? MINT : v > .66f ? RUST : v > .33f ? AMBER : PAPER); gfx.text(X + 318, y + 13, 24, job.barName, PAPER, .95f, F_REG, 0, true); }
    if (t && t->work > 0 && job.work > 0) { gfx.rect(807, 797, 306, 14, INK, .8f); gfx.rect(810, 800, 300 * sat(job.work / t->work), 8, AMBER); if (job.busy) gfx.text(960, 782, 24, "Stay close", PAPER, 1, F_REG, 1, true); }
    if (s->kind == ST_SWEEP) { const bool red = job.eye > LOOKS, soon = job.eye > WARNS; gfx.text(960, 170, 40, red ? "Don't move" : soon ? "Stop" : "Go", red ? RUST : soon ? AMBER : MINT, 1, F_BOLD, 1, true); }
    if (s->kind == ST_CREEP) { const int k = quietOne(); V2 q; if (k >= 0 && use != U_JOB && gfx.project(foes[size_t(k)].pos + V3{0,2.2f,0}, q)) { const char* b = rm ? "Play" : "X"; const float w = std::max(40.f, gfx.textW(24, b, F_BOLD) + 22); gfx.rect(q.x - 70, q.y - 40, w, 38, PAPER, .95f); gfx.text(q.x - 70 + w / 2, q.y - 12, 24, b, INK, 1, F_BOLD, 1); gfx.text(q.x - 58 + w, q.y - 12, 26, "Quietly", PAPER, 1, F_BOLD, 0, true); } }
}
// for the playtester: where the next thing to do is, and whether he has to stand still beside it
bool Game::jobGoal(V3& at) const { const Stage* s = stageNow(); if (!s) return false; if (s->kind == ST_HIDE) { at = job.hide; return true; } const Task* t = placeOf(*s) >= 0 ? taskOf(s->kind, placeOf(*s), job.step) : nullptr; if (!t) return false; at = taskAt(*t); return true; }
int Game::jobSteps(StageKind k, int place) { int n = 0; while (taskOf(k, place, n)) n++; return n; }
