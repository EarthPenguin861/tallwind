# Tallwind

An original comic-style tether-swinging game for Apple TV. You are Wren, a rooftop courier in Port Caldera.
Ten story chapters, 18 side jobs, 30 paper kites, 8 landmarks, and trouble in the streets.

- `src/` the game: plain C++17 and OpenGL ES 3, no engine. City, characters, animation, sound and music are all generated in code.
- `tvos/` the Apple TV shell, icon art and `build.sh` (needs a Mac with Xcode; `.github/workflows/tvos.yml` runs it on GitHub).
- `linux/` a headless playtester. `linux/play.sh 240 story0 act1 swing` rebuilds and lets a bot play those modes in parallel.
- `tools/` the scripts that baked the font atlas and the icon.

The interface font is Cantarell (SIL Open Font License 1.1).
