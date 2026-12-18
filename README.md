# Clockwise & family (mod)

**Clockwise is by Cici. This is a mod of it.**

Desktop pets for Windows, macOS, Linux and the web. Grab the latest downloads from [Releases](https://github.com/gigachadtrey/clockwise-modded/releases/latest).

---

## Source notes (from the original Windows version)

Windows desktop pets (shimeji-style) in plain C, with the characters drawn as vector art in Python.
Nine characters: Clockwise (with his teen head), Counterclockwise, Mina, Yottsu, Brandon, Gabrielle, Cici, Elia, No Name.

## Folders

| Path | What it is |
|---|---|
| `src/core.h` | **Everything the pets do**, with no Windows code in it: behaviour, rigid-body ragdoll physics glue, window hanging, ledge sitting, pet-to-pet collisions, talking to each other, accessories, gun mode. Most of the behaviour and physics come from Trey's Linux port. |
| `src/main.c` | The Windows side only: layered windows, speech bubbles, menus, tray icon, mouse input, 60 Hz timing, the blood layer, gunshot sounds, custom pictures (GDI+), settings.ini |
| `src/physics.h` | Trey's 2D rigid-body engine: pixel-accurate outlines, joints with limits, friction, bounce, the mouse "pin" |
| `src/lines.h` | Everything they say: line lists per character and situation, conversations, who shouts what when someone is thrown or goes down |
| `src/gore.h` | Blood: droplets, stains on the taskbar and window tops, pools, wounds, the weapons table |
| `src/wear.h`, `src/sprites.h` | Where accessories sit on the head/face/neck; rotated sprite drawing |
| `src/pixels.h`, `src/puff.*` | Image helpers (RLE, resizing, bubble shape) and Mark Adler's inflate |
| `src/frames.h`, `src/frames_data.c` | **Generated** by `art/export.py`: every frame, the six ragdoll layers per pose, joints, accessories. The pixels live in `res/Clockwise.dat` and `res/art/*.bin`; `src/art_blobs.c` builds them in (Windows uses resources). After running a `tools/*_render.m`, run `python3 tools/pack.py` |
| `res/Clockwise.dat` | **Generated** by `art/export.py` too: the same compressed art, which `res/app.rc` embeds into the exe as resource 100 (an old `Clockwise.dat` next to the exe is still accepted as a fallback) |
| `art/render.py`, `art/poses.py` | The vector rig and the pose library |
| `art/newchars.py` | Brandon, Gabrielle, Cici, Elia, No Name: clothes, bodies, heads |
| `art/accessories.py` | The built-in accessories and how each head fits them |
| `art/newlines.py` | Writes the new characters' lines and the 9x9 reaction tables (already merged into `src/lines.h`) |
| `tests/test_core.c` | Headless test: runs `core.h` on a fake desktop with scripted mouse/windows and writes a video |
| `tests/physics_test.c` | Trey's unit tests for `physics.h` |
| `linux/` | Trey's Linux/X11 version as it was (not updated: it still expects the old art export) |

## Build the exe

You get one file, **Clockwise.exe**. The art is built into it (as a resource), so nothing else has to sit next to it.

- Windows: double-click `build.bat`. It uses MinGW-w64 `gcc` if it's on your PATH (e.g. [w64devkit](https://github.com/skeeto/w64devkit) or MSYS2), otherwise Zig (`winget install zig.zig`).
- Linux/macOS: `./build.sh` cross-compiles the same files (`sudo apt install gcc-mingw-w64-x86-64`, or `brew install mingw-w64`).

Note on a single exe: an earlier single-file build was flagged by Windows Defender's guessing scanner (a small program carrying a big packed blob looks like malware hiding a payload) when built with Zig. The art now goes in as a normal Windows resource and the build uses MinGW, which helps, but if Defender complains, tell it the file is yours. Original note, kept for history: Windows Defender's guessing scanner flagged an earlier single 11 MB exe (a small program carrying a big packed blob looks like malware hiding a payload) built with Zig. Keeping the art in `Clockwise.dat`, linking every Windows library normally, and building with MinGW keeps the exe looking like the ordinary program it is.

## Change the art

```
cd art
pip install cairocffi pillow numpy
python preview.py out.png brandon,cici stand,walk1,sit      # look at a few frames
python export.py                                            # regenerate frames.h, frames_data.c (copy into src/) and Clockwise.dat (copy into res/)
```

## Test without Windows

```
cc -O2 -Isrc tests/test_core.c src/frames_data.c src/art_blobs.c src/puff.c -lm -o /tmp/tc
/tmp/tc out.mp4 all      # throw, window jump, gun mode, death + revive   (also: hang, new)
```
Speech is printed as it happens; the video shows the fake desktop.

## Where things are in core.h

- **Behaviour:** `choose_next()` (what they do when idle) and `step()` (the 30 ms state machine).
- **Physics:** `phys_frame()` runs every 1/60 s: `fall_frame`, `ragdoll_frame`, `getup_frame`, `drag_frame`, `whang_frame` (hanging from a window), `edge_frame` (sitting on a ledge). `limbs_begin()` splits him into torso/head/arms/legs.
- **Throws:** `end_drag()`; `window_dice()` decides which window tops catch a thrown pet.
- **Hanging out:** `go_hang_out()`, `start_talk/hug/tag/comfort()`; the `ST_TALK`/`ST_HUG`/`ST_CHASE`/`ST_FLEE` cases in `step()`.
- **Gun mode:** `shoot_pet()`, `go_down()`, `revive()`, `bleed_tick()`.
- **Accessories:** `acc_rebuild()`, `dressed()` (on frames), `limbs_extras()` (on the ragdoll).
- **Physics toys:** `SET_NAME` / `SET_OPT` / `settings_apply()`.

---

## 2026 update (all three systems)

New friends **Trey**, **Circuit**, **Pierre**, **Rock**, **Kai**, **Playerz**, **Dew**, **Maxi** and **Aaden**, friends that may grab your mouse pointer, *Bring all friends*, longer speech bubbles, Big by default,
and a new Linux front-end on the shared engine. See **UPDATE-INSTRUCTIONS.md** for how to update macOS, Windows and Linux.

## Actions

Every character has one of their own (`src/uniques.h`); there are two-, three- and four-pet games and the aimed ones
(`src/gangs.h`); Kai's flight, Yottsu's helicopter, Trey's head hops and jumping at pets who hang off windows
(`src/tricks.h`); Aaden telling Trey to work on jumpline, which gets him lasered across the screen (`src/gangs.h`); and towers that hang from the top bar or join it to the floor (`src/towers.h`). They happen on their own.
