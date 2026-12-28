// Chooses the picture size: as large as the graphics chip can draw in time. Shared by the Apple TV and a simulation on the Pi (mode "pace").
#pragma once
#include <algorithm>
#include <cmath>
struct Pace {
    float least = .50f;                              // the smallest size worth looking at
    float res = .57f; bool slow = false;             // share of 1280x720; slow: 30 pictures a second instead of 60
    // Once per picture. gpu: milliseconds the chip was busy with the newest finished picture, 0 when unknown. dt: seconds since the last one.
    // place: 0 outdoors, 1 indoors. sharper: the player prefers 30 pictures a second at a larger size.
    void step(float gpu, float dt, int place, bool sharper) {
        const float T = slow ? 1000 / 30.f : 1000 / 60.f, late = dt * 1000 > T * 1.3f ? 1.f : 0.f; missed += (late - missed) * .08f;
        if (place != at || sharper != asked) { // start at the size that held here last time
            if (at >= 0 && !slow) kept[at] = res; at = place; asked = sharper; slow = sharper; res = sharper ? .85f : kept[place]; patience = 2; calm = held = bad = 0; rest = LAG; over = 0; mean = 0; missed = 0; return;
        }
        if (slow && !asked && (held += dt) > stay) { slow = false; res = least; stay = std::min(stay * 2, 60.f); held = 0; rest = LAG; mean = 0; return; } // try 60 again
        if (rest > 0) { rest--; return; }              // pictures of the old size are still on their way
        if (gpu <= 0) gpu = missed > .25f ? T * 1.12f : T * .87f; // no clock: judge by the pictures that came late
        mean = mean > 0 ? mean + (gpu - mean) * .3f : gpu; sinceUp += dt; over = gpu > T * .97f ? over + 1 : 0;
        if (over >= 2) {
            if (res > least + .005f) { // at once, by as much as is needed: about a third of the time does not depend on the size
                const float k = std::pow(T * .91f / std::max(mean, gpu), .75f); patience = sinceUp < 1 ? std::min(patience * 2, 30.f) : patience; set(res * std::clamp(k, .72f, .97f)); bad = 0; return; }
            bad = mean > 1000 / 42.f && !slow ? bad + dt : 0; if (bad > 2.5f) { slow = true; held = bad = 0; res = .80f; rest = LAG; mean = 0; } // 30 is the last resort, for places that stay under 42
            calm = 0; return;
        }
        calm = missed < .15f ? calm + dt : 0; const bool room = mean < T * .85f;
        // Plenty of room: grow soon. Nearly full: try a little more now and then, because the chip runs slower when it has little to do.
        if (res < 1 && (room ? calm > .4f && sinceUp > .4f : calm > patience)) { sinceUp = 0; set(std::min(1.f, room ? res * std::min(1.05f, std::sqrt(T * .91f / std::max(mean, 1.f))) + .005f : res + .02f)); }
    }
private:
    static constexpr int LAG = 5; int at = -1, rest = 0, over = 0; bool asked = false; float kept[2] = {.57f, .69f}, patience = 2, calm = 0, held = 0, stay = 10, bad = 0, mean = 0, missed = 0, sinceUp = 9;
    void set(float r) { res = std::clamp(r, least, 1.f); rest = LAG; calm = 0; over = 0; mean = 0; }
};
