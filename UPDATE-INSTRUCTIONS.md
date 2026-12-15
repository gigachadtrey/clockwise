# Updating Clockwise & family (macOS, Windows, Linux)

This zip is one source tree for all three systems plus the ready-built macOS app.
All three versions share `src/core.h` (everything the pets do), so they get the same friends and features:

* **Trey**, **Circuit**, **Pierre**, **Rock**, **Kai**, **Maxi** (original gray-skinned kid, Swedish + English, loves trains and chess), **Playerz** (roblox-style avatar who talks about Rock and AI) and **Dew** (blunt plain black chess rook with legs) (a protogen who mixes English, Japanese and Chinese) (an original kid in a fur-hooded parka who keeps plugging his "RockOS") (new friends, drawn in the same style as the others; Pierre is a sleepy original fluffy creature who loves sandwiches; Trey is a lowercase-slang dev, Circuit is a Doom modder who plays chess)
* **Friends may grab the cursor**: now and then (rarely) a friend leaps at your mouse pointer and either hangs from it and swings,
  or drags it down and runs off with it. Shake the mouse to make them let go. Toggle: right-click > Physics toys > Friends may grab the cursor.
* **Bring a friend > Bring all friends**
* Speech bubbles stay up 3x as long (until the next line replaces them)
* **Big** is the default size until you pick another one
* New jump/run-with-the-cursor poses (built at run time from the existing frames)

Your settings (size, outfits, physics toys) are kept: they live outside the program in each system's own place.

> **Honest status:** the macOS app is built and was tested. The Windows and Linux programs could **not be built on the Mac
> this was made on**, so those two are shipped as source plus build scripts. The Windows `main.c` change is small
> (the same hooks the macOS build uses); the Linux front-end is **new** (`linux/main_linux.c`, see below). Both were only syntax-checked
> here. If either one fails to build or acts oddly, that is the first place to look.

---------------------------------------------------------------------------------------------------

## macOS (ready to use)

1. Quit Clockwise (menu-bar icon > right-click > *Bye everyone*).
2. Drag `Clockwise.app` from this zip into **/Applications**, replacing the old one.
3. First launch: right-click the app > *Open* (it is ad-hoc signed, not notarised).

To rebuild instead (needs `xcode-select --install` only):

    sh build-macos.sh        # makes Clockwise.app, universal arm64 + x86_64

Settings live in `defaults read com.clockwise.desktop-pets`. To start over: `defaults delete com.clockwise.desktop-pets`.

## Windows

You need `Clockwise.exe` **and** `Clockwise.dat` in the same folder.

* **Easiest:** build on any Linux/macOS machine (or WSL) with MinGW-w64:

      # Debian/Ubuntu: sudo apt install gcc-mingw-w64-x86-64      macOS: brew install mingw-w64
      sh build.sh        # -> Clockwise.exe + Clockwise.dat

  (`build.sh` falls back to Zig if MinGW is missing, but Windows Defender flags Zig-built exes more often.)
* On Windows itself: `build.bat` (see its header for the toolchain it expects).

Then close the running Clockwise (tray icon > right-click > *Bye everyone (exit)*), copy the new `Clockwise.exe` and `Clockwise.dat`
over the old ones, and start it. Settings stay in `%APPDATA%\ClockwiseFamily\settings.ini`.

What changed in `src/main.c` for Windows: it defines `CW_CURSOR_GRAB`, provides `cursor_warp` (SetCursorPos) and `mouse_buttons`
(GetAsyncKeyState), adds the two menu entries, the Big default and the 3x bubble time. `Clockwise.dat` is unchanged
(Trey is drawn into `src/trey_data.h`, compiled into the exe).

## Linux (X11, and Wayland through XWayland)

`linux/main_linux.c` is a **new front-end on the shared engine** (it replaces the old stand-alone one, which is kept as
`linux/legacy/main_linux_legacy.c` if you ever need it). Install the build packages, then:

    # Debian/Ubuntu
    sudo apt install build-essential pkg-config libx11-dev libxext-dev libxrender-dev libxft-dev libfontconfig1-dev libfreetype6-dev
    sh linux/build-linux.sh        # -> ./Clockwise
    ./Clockwise                    # or: ./Clockwise tiny|medium|big

(Fedora and Arch package names are in the header of `linux/build-linux.sh`.) Replace your old `Clockwise` binary with the new one.
Settings are in `~/.config/clockwise-family/settings.ini`.

Differences from the old Linux build: the right-click menu is drawn by the program itself (no Qt helper), and for now there is **no tray icon,
no gunshot sound, and no "choose your own accessory picture"**. Only X11/XWayland windows can be stood on (native Wayland windows are invisible
to X11 programs). A compositor is needed for the soft blood layer; without one pets are drawn as hard-edged shaped windows.

---------------------------------------------------------------------------------------------------

## Notes for developers

* `src/frames.h` was edited by hand to add `SET_TREY`. Running `art/export.py` regenerates it and would drop that line (re-add it before `SET_COUNT`).
* Trey's art is generated by `tools/trey_render.m` (macOS only: `clang -fobjc-arc -framework Cocoa tools/trey_render.m -o trey_render && ./trey_render src/trey_data.h`).
  Dialogue is in `src/lines.h` (the `TR_*` lists).
* The macOS front-end is `src/main_macos.m`; `tests/mac_hook.h` is the scripted test hook (`-DCLOCKWISE_TESTHOOK`).
* `src/frames.h` also has `SET_CIRCUIT` (hand-added). Circuit's art: `tools/circuit_render.m` -> `src/circuit_data.h`.
* `src/frames.h` also has `SET_PIERRE` (hand-added). Pierre's art: `tools/pierre_render.m` -> `src/pierre_data.h`.
* `src/frames.h` also has `SET_ROCK` (hand-added). Rock's art: `tools/rock_render.m` -> `src/rock_data.h`.
* `src/frames.h` also has `SET_KAI` (hand-added). Kai's art: `tools/kai_render.m` -> `src/kai_data.h`. Kai's Japanese/Chinese lines need a font with those characters: fine on macOS and Windows; on Linux the bubble font has no fallback yet, so they may show as boxes unless your default Sans covers CJK.
* `src/frames.h` also has `SET_PLAYERZ` and `SET_DEW` (hand-added). Art: `tools/playerz_render.m`, `tools/dew_render.m` -> `src/playerz_data.h`, `src/dew_data.h`.

---------------------------------------------------------------------------------------------------

## Building Windows, Linux and macOS on GitHub (no tools needed on your own computer)

`.github/workflows/build.yml` builds all three for free on GitHub's servers:

1. Create a new **private** repository on github.com and push this folder to it
   (`git init`, `git add .`, `git commit -m "Clockwise"`, `git remote add origin <your repo url>`, `git push -u origin main`).
   If the pushed folder is a few hundred MB that is fine; the biggest single file is under 100 MB.
2. Open the repository's **Actions** tab. The build starts by itself on every push (or press *Run workflow*).
3. When it finishes (about 3-5 minutes), open the run and download the artifacts at the bottom:
   `Clockwise-Windows` (Clockwise.exe + Clockwise.dat: keep them together), `Clockwise-Linux` (Clockwise), `Clockwise-macOS` (zipped app).
4. The Linux job also starts the program on a virtual screen for a few seconds as a smoke test. A red cross on a job means the build
   failed: open it and read the log; that is the quickest way to find a typo in the Windows or Linux code, which could not be compiled before.
* `src/frames.h` also has `SET_MAXI` (hand-added). Art: `tools/maxi_render.m` -> `src/maxi_data.h`.
