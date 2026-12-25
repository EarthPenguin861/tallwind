#pragma once
// Things people shout, mutter and call out while you play.
enum BarkKind { BK_FIGHT, BK_HURT, BK_LOW, BK_WON, BK_LAUNCH, BK_ROAM, BK_KITE, BK_THANKS, BK_SEEN, BK_DOWN, BK_CROWD, BK_WANTED, BK_GADFLY, BK_GLITCH, BK_WEAVER, BK_COUNT };
struct Bark { BarkKind kind; const char *who, *text; }; extern const Bark BARKS[]; extern const int BARK_N;
