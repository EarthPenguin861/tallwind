// What there is to find indoors, and what it adds up to.
#include "rooms.h"
const PlaceInfo PLACES[PLACE_N] = {
    {"Home, Pell Street", "Work out what Apex did to you", {140,-50}, {nullptr, nullptr, -1, nullptr, {}}, {nullptr, {}, 0, nullptr, nullptr}},
    {"Apex parts depot", "Find a motor, a drum and a regulator", {-180,200}, {"Cage", "1987", -1, "Locked. Somebody must have written the code down.", {7.7f,0,.4f}}, {nullptr, {}, 0, nullptr, nullptr}},
    {"Flat 4, Canal Street", "Find out why everyone left", {-130,-130}, {nullptr, nullptr, -1, nullptr, {}},
        {"Why is the whole block empty?", {"There was a gas leak", "Apex walked them out", "They were paid to go"}, 1, "The cooker is still lit. If there was a gas leak, I'd be part of the ceiling.", "A fake notice, no phones, men in grey. Apex took them."}},
    {"Canal Street launderette", "Find where they were taken", {-230,-190}, {"Back room", nullptr, 0, "Locked. There's a hook for the key, and no key.", {1.7f,0,.4f}},
        {"Where did they go?", {"To the hospital", "Out of the city by van", "Down, under the street"}, 2, "Then why is there a hole in the floor with a cable coming out of it?", "Forty-two people went down that hole. The filament goes with them."}},
    {"Sam's flat", "Find what Sam wanted you to have", {200,140}, {"Safe", "1206", -1, "Four numbers. Sam would have picked a day he liked.", {.85f,0,-2.05f}},
        {"What was Sam doing at Apex?", {"Just guarding the lab", "Counting the people they lost", "Looking for a better job"}, 1, "Nobody fills a whole notebook with crosses because they're bored.", "He kept a list, every night for a year. Somebody had to know their number."}},
    {"Glitch's place", "Find out where Glitch went", {-40,250}, {nullptr, nullptr, -1, nullptr, {}},
        {"Where is Glitch now?", {"On the roof across the road", "Back at Apex", "Out getting noodles"}, 0, "They left the noodles. And nobody goes back to Apex.", "Nobody runs a tram's worth of power to an empty roof."}},
    {"Lab Six", "Work out what happened to you", {-120,360}, {"Steel cabinet", "0041", -1, "Four digits. It's an office. Someone has stuck a note somewhere.", {-7.1f,0,-1.0f}},
        {"Was it an accident?", {"Yes, the tank was old", "Sam got it wrong", "No. Someone opened the valve"}, 2, "I'd love that to be true. But valves don't turn themselves.", "Somebody stood right here, waited until I was under it, and turned the wheel."}},
    {"Apex Records", "Find the applicants' files", {300,-160}, {"Strongbox", nullptr, 0, "Locked, and there's no keypad. An actual key. How old is this place?", {0,0,4.9f}},
        {"Who is Subject 000?", {"Voss himself", "Voss's old partner, E.", "Someone who died years ago"}, 1, "The file says 'connected', not 'closed'. And Voss is still in all the photos.", "E. The one with no face. And whoever E is, they're still plugged in."}},
    {"Under the old mill", "Find out who the Weaver is to you", {220,-330}, {nullptr, nullptr, -1, nullptr, {}},
        {"What does the Weaver want from you?", {"To kill you", "To sell you back to Apex", "To not be the only one"}, 2, "They've had years of chances, and a whole wall of photos. That isn't it.", "They're not hunting me. They're lonely. That's so much worse."}},
    {"Voss's office", "Find a way to stop the Loom", {42,-90}, {"Wall safe", "2009", -1, "Four digits. Something Voss is proud of, I bet.", {6.2f,0,.2f}},
        {"How do you stop the Loom?", {"Cut three anchors, then the core", "Turn off the city's power", "Ask Voss nicely"}, 0, "The anchors carry their own power. And I've met Voss.", "Hospital, fire station, bridge. Then all the way up."}},
};
#define NEED true
#define EXTRA false
const std::vector<Find> FINDS = {
    // The flat
    {PL_FLAT, T_PAPER, {}, 0, "Contract", nullptr, "Apex Dynamics, temporary maintenance. One night, cash. 'The contractor accepts all outcomes.'", "A stamp: LAB SIX ONLY. DO NOT REASSIGN.", "The advert said mopping.", NEED, false},
    {PL_FLAT, T_JACKET, {}, 0, "Work jacket", nullptr, "Stiff all down the back, where it ran in. It has glued itself to the duvet.", nullptr, "Priya is going to charge me for that duvet.", NEED, false},
    {PL_FLAT, T_PHONE, {}, 0, "Your phone", "Lift the cushion", "Nineteen missed calls. The last one is the landlord, two hours after the news said you were dead.", nullptr, "He wanted to know who's covering the month.", NEED, false},
    {PL_FLAT, T_NIGHTLIGHT, {}, 0, "Night light", nullptr, "A little wooden moth with paper wings. It has been on every night since you were six.", nullptr, "It came with the flat. That's what we tell people.", EXTRA, false},
    {PL_FLAT, T_PAPER, {}, 0, "Shopping list", nullptr, "Priya's writing. Rice, onions, washing powder, 'whatever Alex eats'.", "Your writing: 'Alex eats everything. Alex is broke.'", "I still am.", EXTRA, false},
    // The depot
    {PL_DEPOT, T_MOTOR, {}, 0, "Drive motor", nullptr, "Made to pull a lift. Small enough to sit on a wrist.", nullptr, "This one's coming home with me.", NEED, false},
    {PL_DEPOT, T_DRUM, {}, 0, "Take-up drum", "Open the crate", "Light, strong, and turned to a hair's width. There are two hundred more in the crate.", nullptr, "They won't miss two.", NEED, false},
    {PL_DEPOT, T_PAPER, {}, 0, "Shift note", nullptr, "'The cage code is the year we were founded. Please stop writing it on the wall.'", nullptr, "So it isn't on the wall any more. Great.", NEED, false},
    {PL_DEPOT, T_PLAQUE, {}, 0, "Company plaque", nullptr, "'Apex Dynamics. Building tomorrow since 1987.'", nullptr, "Thank you, marketing.", NEED, false},
    {PL_DEPOT, T_DRIVE, {}, 0, "Regulator", nullptr, "It decides how much goes through, and when. Exactly what your body can't do.", nullptr, "Hello, self-control.", NEED, true},
    {PL_DEPOT, T_LUNCH, {}, 0, "Lunchbox", nullptr, "A label on the lid: 'S. OKORO. I count my biscuits.'", nullptr, "Six. I'm leaving you six, Sam.", EXTRA, false},
    {PL_DEPOT, T_PAPER, {}, 0, "Delivery slip", nullptr, "Forty drums of black filament. Deliver at night, to a cellar on Canal Street.", nullptr, "That's Dez's aunt's street. What do they need that for?", EXTRA, false},
    // Canal Street
    {PL_CANAL, T_PLATE, {}, 0, "Dinner", nullptr, "Rice and beans for four. One fork is still standing up in it. It's warm.", nullptr, "Nobody leaves beans like this on purpose.", NEED, false},
    {PL_CANAL, T_PAPER, {}, 0, "Safety notice", nullptr, "'GAS LEAK. Leave now. Leave all phones with the safety team.'", nullptr, "There's no smell of gas. The cooker's still on.", NEED, false},
    {PL_CANAL, T_BAG, {}, 0, "Canvas bag", "Open the bag", "Phones. Dozens of them, one still ringing. Nobody was allowed to call.", nullptr, "It says 'Mum'. I can't answer that. What would I say?", NEED, false},
    {PL_CANAL, T_DRAWING, {}, 0, "Child's drawing", nullptr, "Tall grey men and a long black rope. The rope goes into the floor.", "In crayon: 'They said bring a coat.'", "They were still here ten minutes ago.", NEED, false},
    {PL_CANAL, T_PHOTO, {}, 0, "Photo of Dez", nullptr, "Dez, aged nine, in a cape made from a curtain. He's pointing at the sky.", "'My hero. Love, Auntie.'", "I'm never letting him forget this. When he's laughing again.", EXTRA, false},
    // The launderette
    {PL_LAUNDRY, T_KEY, {}, 0, "Washer three", "Open the washer", "Someone put one brass key through a hot wash. It was never meant to be found.", nullptr, "Somebody on this street was thinking.", NEED, false},
    {PL_LAUNDRY, T_FOLDER, {}, 0, "Clipboard", nullptr, "Forty-three names, forty-two ticks. The last line is Junie Park, nine years old. No tick.", nullptr, "So where are you, Junie Park?", NEED, false},
    {PL_LAUNDRY, T_JAR, {}, 0, "Filament end", nullptr, "Black thread, warm to the touch, humming. It pulls gently, downwards.", nullptr, "It's not a cable. It's more like a finger.", NEED, true},
    {PL_LAUNDRY, T_COAT, {}, 0, "Yellow raincoat", nullptr, "Child size, on a hook. It's still swinging.", nullptr, "Hello? I'm a friend. I know how that sounds.", NEED, true},
    {PL_LAUNDRY, T_PARCEL, {}, 0, "Lost sock box", nullptr, "Sixty-one socks and a note: 'Take a friend home.'", nullptr, "I think one of these is mine.", EXTRA, false},
    // Sam's flat
    {PL_SAM, T_WHEEL, {}, 0, "Wheel photo", nullptr, "Sam and a woman with a huge laugh, on the Big Wheel, at the very top.", "'Stuck up here for three hours. Best day. 12/06.'", "You never said you were married. I never asked.", NEED, false},
    {PL_SAM, T_UNIFORM, {}, 0, "Uniform", nullptr, "Pressed and folded. The Apex badge has been unpicked, one stitch at a time.", nullptr, "He'd already quit. He just hadn't told them.", NEED, false},
    {PL_SAM, T_PARCEL, {}, 0, "Parcel", "Open the parcel", "Winter gloves, too big for Sam. The card says: 'For the kid. For hands that won't switch off.'", nullptr, "The receipt's from the day I robbed the depot. I never even said thank you.", NEED, false},
    {PL_SAM, T_BOOK, {}, 0, "Sam's notebook", nullptr, "Lab Six, every night shift for a year. Forty numbers, forty crosses. Then: '41. Still breathing. Not this one.'", nullptr, "Not this one.", NEED, true},
    {PL_SAM, T_RECORDER, {}, 0, "Tape recorder", nullptr, "Sam's voice: 'If I'm not back, try the one who calls themselves Glitch. Over the old arcade. Angry, but not wicked.'", nullptr, "You were trying to help Glitch too. Of course you were.", NEED, true},
    {PL_SAM, T_MUG, {}, 0, "Two mugs", nullptr, "One is used every day. The other has a ring of dust in it.", nullptr, "...", EXTRA, false},
    {PL_SAM, T_PAPER, {}, 0, "Tide table", nullptr, "Every low tide this month is circled. In the margin: 'way in under the wall?'", nullptr, "You were going to go looking for them. By yourself, with a torch.", EXTRA, false},
    // Glitch's place
    {PL_DEN, T_PHONE, {}, 0, "Lift controls", nullptr, "Three lifts, three sliders. The third has been dragged up and down so often the screen is worn.", nullptr, "Glitch tried to stop it. At the end. It didn't stop.", NEED, false},
    {PL_DEN, T_CARD, {}, 0, "Staff card", nullptr, "Apex Dynamics, city systems.", "Reason for leaving: 'Read a file.'", "One file. How bad does one file have to be?", NEED, false},
    {PL_DEN, T_PAPER, {}, 0, "Electricity bill", nullptr, "Enough current for a small tram. The address is the roof across the road.", nullptr, "What do you keep on a roof that eats like a tram?", NEED, false},
    {PL_DEN, T_PHONE, {}, 0, "Unsent message", "Lift the cushion", "'I didn't know there was somebody in the third one.' Typed and deleted forty times.", nullptr, "...That doesn't fix it. But I'm glad I read it.", NEED, false},
    {PL_DEN, T_NOODLES, {}, 0, "Cold noodles", nullptr, "Dinner for one, two days old, next to a full keyboard.", nullptr, "We'd have got on, in some other city.", EXTRA, false},
    // Lab Six
    {PL_LAB, T_VALVE, {}, 0, "Valve wheel", nullptr, "Closed is painted at the top. The arrow points to the floor. It was turned by hand, all the way.", nullptr, "This was above my head the whole time.", NEED, false},
    {PL_LAB, T_FOLDER, {}, 0, "Shift rota", nullptr, "Your name, on the right night, in the right room. The page was printed six weeks before you applied.", "Pencilled: 'Moreno = applicant 41'", "They picked me. Then they waited for me to be broke enough.", NEED, false},
    {PL_LAB, T_PAPER, {}, 0, "Sticky note", nullptr, "'Steel cabinet: applicant number. FOUR digits. Yes, with the zeros.'", nullptr, "Every office has one of you, and I love you.", NEED, false},
    {PL_LAB, T_FOLDER, {}, 0, "Your file", nullptr, "Project Silk. Soldiers who can live anywhere. 'Subject 001: successful.' The photo is you, asleep on the bus.", nullptr, "I'm not a subject. I had an exam that week.", NEED, true},
    {PL_LAB, T_RECORDER, {}, 0, "Camera tape", nullptr, "One minute is missing, cut cleanly out. The label says 'E. requested this.'", nullptr, "Who's E?", EXTRA, false},
    {PL_LAB, T_GLOVES, {}, 0, "Guard's gloves", nullptr, "Sam's work gloves, stuck to the floor. This is where Sam knelt down to pick you up.", nullptr, "He ruined his good gloves on me.", EXTRA, false},
    // Records
    {PL_RECORDS, T_KEY, {}, 0, "Desk drawer", "Open the drawer", "A small steel key, taped under a packet of mints.", nullptr, "And a mint. Thank you.", NEED, false},
    {PL_RECORDS, T_BOOK, {}, 0, "Applicant ledger", nullptr, "Forty-one names in fountain pen. Forty are crossed out with a ruler.", nullptr, "They used a ruler. They wanted it to look tidy.", NEED, false},
    {PL_RECORDS, T_LABPIC, {}, 0, "Scratched photo", nullptr, "Two young scientists by the first tank. One is Voss. The other's face has been scratched away, slowly.", "'A. and E. The first thread.'", "That took someone a whole evening.", NEED, false},
    {PL_RECORDS, T_FOLDER, {}, 0, "Subject 000", nullptr, "No name. No photo. Status: 'connected'. There's no end date.", nullptr, "Before me there was a zero.", NEED, true},
    {PL_RECORDS, T_FOLDER, {}, 0, "Intake list", nullptr, "Canal Street, forty-two people. 'Holding, nine floors down. All alive. Keep them that way until Phase Two.'", nullptr, "Alive. They're alive. Okay. Okay.", NEED, true},
    {PL_RECORDS, T_PAPER, {}, 0, "Tea order", nullptr, "Eleven teas, one coffee, and one 'hot water, for downstairs'.", nullptr, "Someone down there drinks hot water. And someone up here remembers.", EXTRA, false},
    // The Weaver's workshop
    {PL_WORKSHOP, T_ALEXPIC, {}, 0, "Wall of photographs", "Look closer", "You at six. You at nine. You, last week, asleep. Every one was taken from above.", nullptr, "I need to buy curtains. I need to buy a different planet.", NEED, false},
    {PL_WORKSHOP, T_NIGHTLIGHT, {}, 0, "Second night light", nullptr, "The same wooden moth as yours. It's never been painted, and it's switched on.", nullptr, "They bought one too. To see if it helps.", NEED, false},
    {PL_WORKSHOP, T_LOCK, {}, 0, "Lock from the depot", nullptr, "The lock from the depot's front door. It was taken out the night before you broke in.", nullptr, "I thought I was good at burglary.", NEED, false},
    {PL_WORKSHOP, T_STRAP, {}, 0, "The chair", nullptr, "Straps on the arms, worn smooth from the inside. The cables go up into the whole city.", nullptr, "Nobody's holding them in it. Not any more.", NEED, false},
    {PL_WORKSHOP, T_PAPER, {}, 0, "Letter to Adrian", nullptr, "'It still hurts. You said a week. I can hear every phone in the city, and nobody ever rings me. E.'", "The postmark is eleven years old. It was never sent.", "Oh, E.", EXTRA, false},
    // Voss's office
    {PL_OFFICE, T_MODEL, {}, 0, "City model", nullptr, "New Manhattan in pale wood. Three pins hold it down with black thread: the hospital, the fire station, the bridge.", nullptr, "The three places people run to. He tied up those first.", NEED, false},
    {PL_OFFICE, T_PAPER, {}, 0, "Speech", nullptr, "'From tonight, nobody will ever have to make a bad decision again.' The pauses are marked in red.", nullptr, "He's practised the smile as well. It's in the margin.", NEED, false},
    {PL_OFFICE, T_PLAQUE, {}, 0, "Award", nullptr, "'Citizen of the Year, 2009. With the thanks of New Manhattan.' It's the only thing in here that gets dusted.", nullptr, "One thank-you, all those years ago. And he kept it by the safe.", NEED, false},
    {PL_OFFICE, T_FOLDER, {}, 0, "Emergency order", nullptr, "'If the operator can't be controlled, release the three anchors, then cut the core by hand, from the roof.'", nullptr, "He's scared of his own operator. Good to know.", NEED, true},
    {PL_OFFICE, T_PAPER, {}, 0, "Newspaper cutting", nullptr, "A bus crash, thirty years ago. The driver chose to swerve. One word is underlined: 'chose'.", "'Mum, Dad, Lena.'", "...So that's where it starts.", EXTRA, false},
    {PL_OFFICE, T_SUN, {}, 0, "Bin", "Look in the bin", "A drawing of a smiling sun, from a school visit. 'To the man who runs the city.'", nullptr, "Nobody's this cartoonish on purpose. I'm taking it home.", EXTRA, false},
};
