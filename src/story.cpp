// Bug-Man: No One Asked For A Hero. A prologue and twelve chapters, each a list of beats (short scenes) around a list of stages.
#include "story.h"
const char* const CAST_NAME[] = {"Alex", "Priya", "Dez", "Sam Okoro", "Junie", "Dr. Voss", "The Weaver", "Gadfly", "Glitch"};
static Palette pal(std::initializer_list<V3> c, float glow = 0) { Palette p; int i = 0; for (V3 v : c) p.c[i++] = v; p.glow = glow; return p; }
// jacket, trousers, boots, hair, skin, accent, dark, light
const Palette CAST_PAL[] = {
    pal({{.29f,.31f,.35f},{.27f,.33f,.43f},{.66f,.65f,.62f},{.21f,.15f,.12f},{.71f,.54f,.44f},{.66f,.63f,.57f},{.12f,.10f,.10f},{.84f,.82f,.79f}}),
    pal({{.22f,.41f,.41f},{.22f,.23f,.30f},{.44f,.29f,.21f},{.13f,.10f,.10f},{.60f,.43f,.34f},{.76f,.64f,.40f},{.12f,.10f,.11f},{.84f,.82f,.79f}}),
    pal({{.60f,.36f,.24f},{.28f,.29f,.32f},{.70f,.67f,.61f},{.12f,.10f,.10f},{.44f,.32f,.26f},{.70f,.68f,.63f},{.13f,.12f,.12f},{.82f,.79f,.75f}}),
    pal({{.23f,.27f,.36f},{.19f,.21f,.27f},{.15f,.14f,.15f},{.55f,.54f,.53f},{.41f,.30f,.24f},{.72f,.62f,.36f},{.13f,.13f,.15f},{.80f,.77f,.73f}}),
    pal({{.80f,.62f,.18f},{.30f,.36f,.48f},{.60f,.22f,.18f},{.42f,.28f,.19f},{.74f,.57f,.47f},{.74f,.70f,.60f},{.24f,.26f,.34f},{.86f,.84f,.81f}}),
    pal({{.26f,.26f,.31f},{.23f,.23f,.28f},{.14f,.12f,.12f},{.62f,.61f,.61f},{.69f,.55f,.48f},{.80f,.80f,.80f},{.30f,.13f,.15f},{.80f,.78f,.76f}}),
    pal({{.24f,.22f,.28f},{.18f,.17f,.22f},{.38f,.36f,.42f},{.70f,.67f,.64f},{.1f,.1f,.1f},{.32f,.27f,.40f},{.14f,.13f,.16f},{.74f,.46f,1.f}}, 2.0f),
    pal({{.29f,.29f,.31f},{.20f,.20f,.22f},{.40f,.40f,.40f},{.32f,.32f,.34f},{.1f,.1f,.1f},{.62f,.39f,.25f},{.14f,.14f,.15f},{1.f,.62f,.18f}}, 1.1f),
    pal({{.20f,.20f,.24f},{.30f,.31f,.35f},{.5f,.5f,.5f},{.26f,.62f,.62f},{.68f,.55f,.49f},{.82f,.30f,.48f},{.14f,.13f,.16f},{.30f,.62f,.66f}}, .7f) };
// suit, trousers, plates, helmet, lenses, amber, dark, pale
const Palette HERO_PAL = pal({{.27f,.28f,.33f},{.22f,.23f,.28f},{.38f,.39f,.43f},{.74f,.74f,.73f},{.78f,.05f,.05f},{.80f,.48f,.10f},{.16f,.16f,.19f},{.69f,.68f,.65f}});

const std::vector<Beat> PROLOGUE = {
    {C_ALEX, "Alex Moreno. Twenty-one, engineering student, two months behind on the rent.", 0},
    {C_ALEX, "Last night I took a maintenance shift at Apex Dynamics. Cash, no questions. I should have had questions.", 1},
    {C_ALEX, "A tank burst in Lab Six. Something warm ran down my back. Then it went in.", 2},
    {C_VOSS, "Apex Dynamics regrets the loss of one contractor in last night's accident. Our thoughts are with his family.", 0, true},
    {C_ALEX, "I'm the contractor.", 1}};

const std::vector<Chapter> CHAPTERS = {
    {"Officially dead", 0, {30,170},
        {{C_PRIYA, "Alex? You're on the news. They spelled your name wrong.", 0, true}, {C_ALEX, "Do dead people pay rent?", 1}, {C_PRIYA, "Come home. Keep off the street, there's an Apex van on every corner.", 0, true}},
        {{ST_GO, "Get home over the roofs", "", 270, 2.6f, 0}},
        {{C_PRIYA, "There's string coming out of your wrists.", 1}, {C_ALEX, "Thread, I think. It won't stop. I'm stuck to my own shirt.", 1}, {C_PRIYA, "You've stopped breathing twice since you sat down.", 1}, {C_ALEX, "I noticed one of those.", 1}}},
    {"Five-finger discount", 0, {-180,120},
        {{C_SAM, "Sam Okoro. Night security. I carried you out of Lab Six and told them you were a body.", 1}, {C_ALEX, "Thanks. Does the job come with a key to the parts depot?", 1}, {C_SAM, "You've been alive again for one day, kid.", 1}, {C_ALEX, "My hands won't switch off. I need motors, a drum and a regulator, and I'm broke.", 1}},
        {{ST_GO, "Break into the Apex depot", "", 95, 1, 0}, {ST_FIGHT, "Deal with the Sentries", "ggg", 0, 0, 0}, {ST_GO, "Get away with the parts", "", 230, 4.1f, 48}},
        {{C_DEZ, "You robbed the company that's hunting you.", 1}, {C_ALEX, "They killed me first.", 1}, {C_DEZ, "I'm serious, man. Is this helping anybody?", 1}, {C_ALEX, "It's helping me.", 2}}},
    {"The name", 1, {120,60},
        {{C_PRIYA, "Your body makes the thread. The spools store it, meter it and aim it. Try not to sneeze.", 1}, {C_ALEX, "And the antennae?", 1}, {C_PRIYA, "Signal. Also, you look ridiculous and I needed that today.", 1}},
        {{ST_RINGS, "Test the spools", "", 10, 99, 0}},
        {{C_DEZ, "Okay. That was the best thing I've ever seen. What do we call you?", 1}, {C_ALEX, "Bug-Man.", 2}, {C_DEZ, "No.", 1}, {C_ALEX, "It's growing on me.", 1}, {C_DEZ, "So does mould.", 1}}},
    {"The empty block", 1, {-60,-60},
        {{C_DEZ, "My aunt's whole block is gone. The buildings are there. The people aren't.", 0, true}, {C_ALEX, "Gone where?", 1}, {C_DEZ, "That's why I'm calling the guy who climbs walls.", 1, true}},
        {{ST_STREET, "Get down to Canal Street", "", 1, 0, 0}, {ST_SCAN, "Find out what happened here", "", 0, 0, 0, {{C_ALEX, "Dinner's still on the table. It's still warm.", 0}, {C_ALEX, "Every phone on the block, in one bag. Nobody was allowed to call.", 0}, {C_ALEX, "Scratches in the kerb. They were walked to something, and it went down.", 0}}},
         {ST_TRAIL, "Follow the black filament", "", 5, 2.2f, 0}, {ST_FIGHT, "Get past the Sentries", "ggrd", 0, 0, 0}},
        {{C_ALEX, "It's a machine. The whole filament is one machine, and it runs under the city.", 0}, {C_WEAVER, "You still sleep with the hall light on, Alex.", 2, true}, {C_ALEX, "Who is this?", 1}, {C_ALEX, "...I never told anyone that.", 1}}},
    {"Paperwork", 2, {220,-60},
        {{C_GADFLY, "Alex Moreno, deceased. That makes this paperwork.", 1}, {C_ALEX, "Hang on. You had every insect in the world and you picked fly?", 1}, {C_GADFLY, "Gadfly.", 2}, {C_ALEX, "You picked fly!", 1}},
        {{ST_LOSE, "Fight Gadfly", "G", 0, 0, 0}, {ST_GO, "Get away. Anywhere.", "", 210, 5.2f, 0}},
        {{C_PRIYA, "You missed dinner. You missed Dez's show. Where are you?", 0, true}, {C_ALEX, "Losing.", 1}, {C_PRIYA, "Losing what?", 1, true}, {C_ALEX, "Blood, mostly. Save me some rice?", 2}}},
    {"Two out of three", 3, {-90,-120},
        {{C_GLITCH, "Hi! I used to write the code for this city. Now I just play with it. Three buildings, three lifts, all full.", 0, true}, {C_ALEX, "Let them go.", 1}, {C_GLITCH, "Come and make me. Quickly, though. The brakes are mine too.", 2, true}},
        {{ST_GO, "Reach the first lift", "", 170, 1.2f, 45}, {ST_FIGHT, "Free the first lift", "ggd", 0, 0, 0}, {ST_GO, "Reach the second lift", "", 190, 3.4f, 45}, {ST_FIGHT, "Free the second lift", "gsd", 0, 0, 0},
         {ST_SCENE, "", "", 0, 0, 0, {{C_SAM, "Kid? It's Sam. I'm in the third one. I went in to get people out.", 1, true}, {C_ALEX, "Stay there. I'm coming.", 2}}}, {ST_LATE, "Reach Sam", "", 430, 0, 11}},
        {{C_ALEX, "I could see the building.", 0}, {C_GLITCH, "Two out of three! That's a pass, right?", 2, true}, {C_PRIYA, "Alex. You got sixty people out tonight.", 0, true}, {C_ALEX, "Say the other number.", 1}, {C_PRIYA, "...One.", 0, true}}},
    {"Other side of the road", 2, {60,120},
        {{C_DEZ, "You stood across the road from Sam's funeral in a helmet.", 1}, {C_ALEX, "I didn't know what to say. I nearly made a joke.", 1}, {C_DEZ, "Sorry works. So does turning up.", 1}, {C_ALEX, "...I'm sorry. I'm going to find Glitch.", 1}},
        {{ST_CHASE, "Keep up with Glitch's drone", "", 26, 314, 0}, {ST_GO, "Corner Glitch", "", 90, 2, 0}, {ST_BOSS, "Break Glitch's walker", "X", 0, 0, 0}},
        {{C_GLITCH, "Okay! Okay. You think Lab Six was an accident? Have you read your own file?", 1}, {C_ALEX, "I have a file?", 1}, {C_GLITCH, "I worked there. Everybody read your file.", 2}}},
    {"Lab Six", 3, {-120,330},
        {{C_PRIYA, "They sealed the lab, but the vents still open onto the roof.", 0, true}, {C_ALEX, "Good. I left my jacket in there.", 1}},
        {{ST_GO, "Get back to Lab Six", "", 190, 2.8f, 0}, {ST_SCAN, "Work out what happened to you", "", 0, 0, 0, {{C_ALEX, "The tank didn't burst. Somebody opened the valve from the outside.", 0}, {C_ALEX, "The shift rota. My name's on it, six weeks before I applied.", 0}, {C_ALEX, "Project Silk. Soldiers who can survive anywhere. 'Subject 001: successful.' That's my photo.", 0}}}, {ST_FIGHT, "Get out of Lab Six", "ssrb", 0, 0, 0}},
        {{C_VOSS, "There was no accident, Alex. There were forty-one applicants and one good result.", 0, true}, {C_ALEX, "I'm a person.", 1}, {C_VOSS, "You are a successful trial. People are what I am trying to fix.", 2, true}, {C_WEAVER, "He told me the same thing, once.", 0, true}}},
    {"The Weaver", 3, {60,-250},
        {{C_WEAVER, "Follow the thread, Alex. You have earned an answer.", 2, true}, {C_ALEX, "That's exactly what a trap would say.", 1}},
        {{ST_TRAIL, "Follow the thread to the Weaver", "", 7, 4.4f, 0}, {ST_FIGHT, "Get past the guards", "dsrg", 0, 0, 0}},
        {{C_WEAVER, "I opened the valve. I sent you the guard, the depot, the fly. Every step you took, I had already tied.", 1}, {C_ALEX, "Sam's dead.", 1}, {C_WEAVER, "And you are stronger. You could be what people become next.", 2}, {C_ALEX, "I don't want to be next. I want to be a guy with a flat.", 1}}},
    {"Round two", 0, {250,60},
        {{C_GADFLY, "They doubled the fee.", 1}, {C_ALEX, "Did you ask them to change the name?", 1}, {C_GADFLY, "I'm going to enjoy this.", 2}},
        {{ST_BOSS, "Beat Gadfly", "G", 0, 0, 0}},
        {{C_GADFLY, "It isn't only you they're collecting. It's everyone. The Loom switches on tonight.", 1}, {C_ALEX, "Why tell me?", 1}, {C_GADFLY, "My sister lives on Canal Street.", 1}, {C_GADFLY, "...It is a stupid name, isn't it.", 2}}},
    {"The Loom", 2, {-150,-40},
        {{C_VOSS, "Citizens of New Manhattan. From tonight, nobody will ever have to make a bad decision again.", 0, true}, {C_PRIYA, "The door won't open. Alex, none of the doors will open.", 0, true}, {C_ALEX, "Sit tight. I've got a pair of scissors.", 1}},
        {{ST_GO, "Reach the hospital anchor", "", 150, .8f, 0}, {ST_FIGHT, "Cut the anchor", "ngg", 0, 0, 0}, {ST_GO, "Reach the fire station anchor", "", 160, 3, 0}, {ST_FIGHT, "Cut the anchor", "nsrg", 0, 0, 0}, {ST_GO, "Reach the bridge anchor", "", 160, 5.2f, 0}, {ST_FIGHT, "Cut the anchor", "nbrd", 0, 0, 0}},
        {{C_DEZ, "Ambulances are moving. You did that.", 0, true}, {C_ALEX, "It's not off. It's just annoyed.", 1}, {C_DEZ, "Then go. And Alex? Come back this time.", 0, true}}},
    {"No more strings", 3, {130,-110},
        {{C_VOSS, "He's locked me out. It isn't mine any more. Moreno, please.", 0, true}, {C_WEAVER, "It was never yours, Adrian.", 2, true}, {C_ALEX, "Why is it always the top floor?", 1}},
        {{ST_TOWER, "Climb Apex Tower", "", 0, 0, 0},
         {ST_SCENE, "", "", 0, 0, 0, {{C_WEAVER, "My name was Elias Venn. I invented Project Silk. I was the first person it worked on.", 1}, {C_ALEX, "Then you know what it did to me.", 1}, {C_WEAVER, "I know what it did for you.", 2}}},
         {ST_BOSS, "Stop the Weaver", "W", 1, 0, 0},
         {ST_SCENE, "", "", 0, 0, 0, {{C_WEAVER, "People don't need another hero. They need someone who can make their decisions for them.", 1}, {C_ALEX, "You know what your problem is?", 1}, {C_ALEX, "You spent so long trying to control everyone that you forgot people can actually make their own choices.", 2}, {C_WEAVER, "Your power runs through the Loom. Cut it, and you may never throw another thread.", 1}, {C_ALEX, "Then I'll take the stairs.", 1}}},
         {ST_FIGHT, "Destroy the Loom", "n", 0, 0, 0}, {ST_FALL, "", "", 0, 0, 0}},
        {{C_JUNIE, "You fell off a building.", 1}, {C_ALEX, "I did. Were you the one shouting?", 1}, {C_JUNIE, "Somebody had to. What's your name?", 1}, {C_ALEX, "Bug-Man.", 2}, {C_JUNIE, "That's a terrible name.", 1}, {C_ALEX, "Yeah. I love it.", 1}, {C_PRIYA, "The doors are open. Dez is making rice. Are you coming home?", 0, true}, {C_ALEX, "On my way. Actually on my way.", 0}}},
};
const Landmark LANDMARKS[] = {
    {"Apex Tower", "Two hundred and forty-four metres of people telling you it's fine."}, {"The Old Light", "Still lit every night. Nobody remembers who pays for it."}, {"Clock Tower", "Four faces, four slightly different times. Relatable."}, {"The Big Wheel", "Closed for repairs since Alex was nine."},
    {"Crane Three", "It leans. Dez says it doesn't. It does."}, {"The Bandstand", "Brass on Sundays, pigeons the rest of the week."}, {"The High Walk", "Trains ran here once. Now it's mostly thyme."}, {"The Quiet Park", "The only place in New Manhattan with no view at all."},
};
const char* const TRACKS[3] = {"Thread", "Spark", "Suit"};
const Upgrade UPGRADES[3][3] = {
    {{"Long thread", "Threads reach further, so tall gaps are swingable."}, {"Elastic thread", "Letting go of a swing throws you harder."}, {"Moth tails", "Hold A while falling to glide."}},
    {{"Live thread", "Tied-up enemies take shocks until they break free."}, {"Wide burst", "Static burst reaches half as far again."}, {"Chain spark", "Every eighth hit in a combo jumps to enemies nearby."}},
    {{"Padding", "40 more health."}, {"Bigger belt", "One more charge for every gadget."}, {"Weighted gloves", "Heavy hits do a third more damage."}},
};
