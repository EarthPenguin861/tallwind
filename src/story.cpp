// The story of Tallwind: ten chapters, each a list of beats (comic panels) around a list of stages.
#include "story.h"
const char* const CAST_NAME[] = {"Wren", "Odile", "Ines", "Tomas", "Director Marrow"};
static Palette pal(std::initializer_list<V3> c) { Palette p; int i = 0; for (V3 v : c) p.c[i++] = v; return p; }
// jacket, trousers, boots, hair, skin, accent, dark, light
const Palette CAST_PAL[] = { {}, pal({{.16f,.60f,.62f},{.24f,.26f,.42f},{.30f,.20f,.26f},{.88f,.88f,.92f},{.62f,.42f,.32f},{.98f,.80f,.30f},{.14f,.10f,.18f},{1,1,1}}), pal({{.98f,.50f,.22f},{.98f,.50f,.22f},{.40f,.24f,.22f},{.16f,.10f,.14f},{.86f,.62f,.46f},{.3f,.7f,.6f},{.14f,.10f,.18f},{1,1,1}}),
    pal({{.20f,.30f,.56f},{.28f,.28f,.36f},{.18f,.14f,.18f},{.60f,.58f,.60f},{.94f,.72f,.58f},{.9f,.9f,.9f},{.14f,.10f,.18f},{1,1,1}}), pal({{.42f,.22f,.52f},{.30f,.16f,.38f},{.12f,.08f,.16f},{.96f,.90f,.70f},{.96f,.80f,.70f},{.95f,.9f,.9f},{.14f,.10f,.18f},{1,1,1}}) };
const std::vector<Chapter> CHAPTERS = {
    {"First parcel", 0, {30,170},
        {{C_ODILE, "You're early. I like that. The last courier used the lift.", 1}, {C_WREN, "The lift doesn't have a view.", 1}, {C_ODILE, "One pot of soup for Tomas at the harbour. The streets are solid, so go over them.", 0}},
        {{ST_GO, "Deliver the soup", "", 280, 2.6f, 85}},
        {{C_TOMAS, "Hot! It's actually hot. How did you do that?", 1}, {C_WREN, "Gravity did most of it.", 1}}},
    {"Company property", 0, {-180,120},
        {{C_ODILE, "Meridian has put machines on the Pell Street roof. They call them Wardens.", 0, true}, {C_WREN, "People grow tomatoes up there.", 1}, {C_ODILE, "Not today they don't. Go and have a word.", 1, true}},
        {{ST_GO, "Reach the Pell Street roof", "", 95, 1, 0}, {ST_FIGHT, "Shut down the Wardens", "ggg", 0, 0, 0}, {ST_FIGHT, "More on the way", "ggr", 0, 0, 0}},
        {{C_MARROW, "Unit nine, report. Unit nine? Who is this?", 2, true}, {C_WREN, "Lost property.", 1}}},
    {"The long way round", 1, {120,60},
        {{C_INES, "You're Wren! I draw the maps. Well, I draw the bits above the maps.", 1}, {C_INES, "There's an old courier line through the towers. I've only ever seen it on paper.", 0}, {C_WREN, "Then let's see if the paper's right.", 1}},
        {{ST_RINGS, "Follow the old courier line", "", 12, 99, 0}},
        {{C_INES, "It's real! All of it! You were upside down for some of it!", 1}, {C_WREN, "Most of it. Good map.", 1}}},
    {"Market day", 1, {-60,-60},
        {{C_TOMAS, "Wardens in the market, Wren. They're fining people for standing still.", 2, true}, {C_WREN, "Tell everyone to stand behind something.", 1}},
        {{ST_STREET, "Get down to the market", "", 1, 0, 0}, {ST_FIGHT, "Clear the market", "ggs", 0, 0, 0}, {ST_STREET, "They have gone round the corner", "", 2, 0, 50}, {ST_FIGHT, "Clear the corner", "gsrd", 0, 0, 0}},
        {{C_TOMAS, "A free fish for life. Fresh, I mean. Not the same fish.", 1}, {C_WREN, "I'll carry it home the slow way.", 1}}},
    {"Dead air", 0, {-90,-120},
        {{C_ODILE, "...ear me? They've put jammers on three ro... every radio in the ci...", 2, true}, {C_WREN, "Three roofs. Got it. I think.", 1}},
        {{ST_GO, "Reach jammer 1 of 3", "", 140, .8f, 0}, {ST_FIGHT, "Break the guard", "ggd", 0, 0, 0}, {ST_GO, "Reach jammer 2 of 3", "", 150, 3.f, 0}, {ST_FIGHT, "Break the guard", "gsrd", 0, 0, 0}, {ST_GO, "Reach jammer 3 of 3", "", 150, 5.2f, 0}, {ST_FIGHT, "Break the guard", "bgr", 0, 0, 0}},
        {{C_ODILE, "There you are. I had an entire conversation with nobody.", 1, true}, {C_WREN, "Did you win?", 1}, {C_ODILE, "Narrowly.", 2, true}}},
    {"Runaway", 2, {220,-60},
        {{C_INES, "A drone just took my route book. Eleven years of drawings!", 1}, {C_WREN, "Which way?", 1}, {C_INES, "That way! And down. And now sort of left!", 0}},
        {{ST_CHASE, "Stay close to the drone", "", 30, 314, 0}},
        {{C_WREN, "One route book. Slightly singed.", 1}, {C_INES, "Wren, look. They marked a page. It's the tower. They want the wind lines.", 1}}},
    {"The quiet pier", 2, {-120,330},
        {{C_TOMAS, "Forty crates came in for Meridian. The crates are walking about.", 1}, {C_WREN, "Then let's send them back to sender.", 1}},
        {{ST_CRANE, "Climb the marked crane", "", 0, 0, 0}, {ST_STREET, "Drop to the pier", "", 3, 0, 0}, {ST_FIGHT, "Send them back", "ggss", 0, 0, 0}, {ST_FIGHT, "The last crate", "bbr", 0, 0, 0}},
        {{C_MARROW, "Do you know what a Warden costs, courier?", 2, true}, {C_WREN, "I can bring you the change in a bucket.", 1}}},
    {"Blackout", 3, {60,120},
        {{C_ODILE, "Marrow's cut the power to the whole hill. Clinic included.", 1, true}, {C_INES, "Three switch rooms, three roofs. You've got minutes, not hours.", 2, true}, {C_WREN, "I only need minutes.", 1}},
        {{ST_GO, "Switch room 1 of 3", "", 170, 2, 40}, {ST_GO, "Switch room 2 of 3", "", 190, 4.4f, 42}, {ST_GO, "Switch room 3 of 3", "", 200, .4f, 44}, {ST_FIGHT, "Hold the switch room", "ddsg", 0, 0, 0}},
        {{C_ODILE, "Lights. Lights everywhere. The clinic sends its love and a biscuit.", 0, true}, {C_WREN, "What kind of biscuit?", 1}}},
    {"Against the wind", 3, {250,60},
        {{C_INES, "The tower's fans are pulling the wind out of every street. That's why nobody can fly.", 1}, {C_WREN, "Except me.", 1}, {C_INES, "Except you, and only because you're stubborn.", 1}},
        {{ST_RINGS, "Ride the last wind line", "", 13, 41, 0}, {ST_FIGHT, "Break through", "dsbr", 0, 0, 0}},
        {{C_WREN, "I can see the top from here.", 0}, {C_ODILE, "Then you know where to go. We're all listening, Wren.", 2, true}}},
    {"Foreman", 3, {130,-110},
        {{C_MARROW, "The roofs are an asset. Assets have owners.", 2, true}, {C_WREN, "I've met the owners. One of them grows tomatoes.", 1}, {C_MARROW, "Foreman. Remove the courier.", 0, true}},
        {{ST_TOWER, "Climb Meridian Tower", "", 0, 0, 0}, {ST_BOSS, "Switch off the Foreman", "", 0, 0, 0}},
        {{C_WREN, "Odile? Open a window.", 0}, {C_ODILE, "Oh. Oh, there it is. I'd forgotten what it sounded like.", 1, true}, {C_INES, "Every line on the map just lit up!", 2, true}, {C_WREN, "Good. I've got parcels.", 1}}},
};
const Landmark LANDMARKS[] = {
    {"Meridian Tower", "Two hundred and forty-four metres. The lift takes a minute."}, {"The Old Light", "Lit every night since the harbour was dug."}, {"Clock Tower", "Four faces, four slightly different times."}, {"The Big Wheel", "Closed for repairs. Has been for years. Lovely up here."},
    {"Crane Three", "Tomas swears it leans. It does lean."}, {"The Bandstand", "Brass on Sundays, pigeons the rest of the week."}, {"The High Walk", "Trains ran here once. Now it's mostly thyme."}, {"The Quiet Park", "The only place in the city with no view at all."},
};
