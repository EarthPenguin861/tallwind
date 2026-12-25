#pragma once
// Voices kept in things you find: the find's name, and what is heard while you hold it.
struct Tape { const char* find; struct { const char *who, *text; } say; };
static const Tape TAPES[] = {
    {"Tape recorder", {"Sam Okoro", "If I'm not back, try the one who calls themselves Glitch. Over the old arcade. Angry, but not wicked."}},
    {"Old voicemail", {"Nia", "Tomas, it's me. There's a man at the door about a gas leak. Call me back, yeah?"}},
    {"Letter to Adrian", {"The Weaver", "It still hurts. You said a week. I can hear every phone in the city, and nobody ever rings me."}},
};
static const char* const LAST_WORDS[] = {"You cut one thread.", "You didn't unravel the whole thing."};   // {"Someone", "You cut one thread."} {"Someone", "You didn't unravel the whole thing."}
