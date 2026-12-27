# Bug-Man

**No one asked for a hero.** An original superhero game for Apple TV: open city, thread swinging, fights and a full story.

You are Alex Moreno, a broke engineering student who was declared dead after a night shift at Apex Dynamics. His body makes silk thread, his wrist spools store and fire it, and his friends hate the name.

- A prologue, twenty-six story chapters told in short scenes, three bosses, and a scene after the credits
- Six choices that can't be undone. They change later scenes, who turns up to help, and how hard some fights are
- Eighteen places to go inside and search: 108 things to pick up, turn over and read, locks whose codes you work out, and a question at the end that you answer from what you found
- Swinging, wall running, zips, slingshot launches, dives and updrafts
- Combos, launchers, dodges, thread yanks, three gadgets and a workbench with nine upgrades
- Hang dazed enemies up from lamp posts, walls, roof edges and ceilings; catch drones and ride them
- Ten side cases, a wardrobe with suits and hairstyles, and choices with a time limit
- 18 side jobs, 30 lost spools, 8 landmarks, and trouble in the streets of New Manhattan

Hero, world and story by EarthPenguin861. The project was first called Tallwind, and the app keeps that name internally so updates install over the old version.

- `src/` the game: plain C++17, no engine. It draws with OpenGL ES 3 on Linux and with Metal on the Apple TV (`metal/`; after changing a shader, run `tools/metal.py`). City, characters, animation and sound effects are all generated in code.
- `music/` the score, written in Python for this game and played with sampled instruments; `python3 music/score.py sound/music` renders it (set `SOUNDFONT` to MuseScore_General.sf2)
- `voice/` the cast and the script. Every voice is invented, designed from a written description with Qwen3-TTS; the Voices workflow records the lines and `voice/pack.py` packs them
- `sound/` the finished music and voices, and `sound/CREDITS.md` for what they are made with
- `models/` programs that sculpt every figure and paint every surface texture when the app is built.
  Rooms are laid out in `interiors.cpp` and `interiors2.cpp` with the furniture in `kit.h`, what can be found in them is written in `finds.cpp`, and their lamp light is worked out when you walk in.
- `tvos/` the Apple TV shell, icon art and `build.sh` (needs a Mac with Xcode; `.github/workflows/tvos.yml` runs it on GitHub).
- `linux/` a headless playtester. `linux/play.sh 240 story0 act1 swing` rebuilds and lets a bot play those modes in parallel; `rooms` checks that everything indoors can be reached.
- `tools/` the scripts that baked the font atlas and the icon.

The interface font is Cantarell (SIL Open Font License 1.1).

## Credits

The people are shaped over the MakeHuman base mesh and targets, which the MakeHuman project released as CC0. `tools/human.py` turns them into `models/human.bin`; the clothes, armour, hair, faces' details and characters are this project's own.
