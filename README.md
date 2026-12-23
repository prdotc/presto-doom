# Presto Doom

**Can it run DOOM? Hell yea, the Presto can!** Load up your favorite WAD on the Pimoroni Presto, plug in the Qw/ST Pad, hear the shotgun through the built-in speaker, watch the rear LEDs go red when you blow up demons with your rocket launcher, turn on God Mode through the Options menu and play Doom across the entire square screen.

[<img src="images/presto-doom.jpg" width="35.1%" alt="DOOM on the Presto with the Qw/ST Pad connected">](https://youtu.be/znX8UtlVZnQ) [<img src="images/presto-doom-gameplay.gif" width="62.4%" alt="Running up the stairs and coming face to face with an imp in DOOM on the Presto">](images/presto-doom-gameplay.mp4)

[Watch on YouTube](https://youtu.be/znX8UtlVZnQ) · [Gameplay MP4 (60 FPS, 20 seconds, with sound)](images/presto-doom-gameplay.mp4) · [Download the 60 FPS GIF](images/presto-doom-gameplay-60fps.gif)

*Watch the glow behind my Presto turn red when I get hit. Click the 30 FPS loop to see the full clip at 60 FPS with sound.*

- Native C and C++ DOOM port for the Presto’s RP2350B.
- Builds on Graham Sanderson’s [embedded port of Chocolate Doom](https://github.com/kilograham/rp2040-doom).
- I tried both graphics modes and kept **full detail**. DOOM looks better that way on the square screen. The renderer skips the edges you can’t see and reuses graphics it’s already decoded.
- I overclocked the RP2350B to **250 MHz** with the core at **1.20 V** and flash reads at **125 MHz**. Thanks to [vwillcox’s Presto Doom fork](https://github.com/vwillcox/presto-doom/tree/f33272248bf5704dcc69e600cf6b0d03b40e0d06) for the clock settings and the approach to reducing screen tearing.
- The **second core** mixes music and sound effects while the first works out what you can see. Between rendering jobs, it updates the screen a few rows at a time, after the display has read them.
- My original goal was 30 FPS. In a 50-second DEMO1 run with registered DOOM, I got **60.0 FPS at 250 MHz** with full detail, up from **48.1 FPS at 150 MHz**. That counts frames sent to the display, including transitions. At 250 MHz the game rendered **58.6 player views per second**. I haven’t timed the shareware build yet.
- **8-bit chiptune music** through the built-in speaker, with DOOM’s original shotgun blasts, doors and demon sounds.
- The game and firmware fit together in flash. Once it’s installed, all you need is USB power and the pad.
- Coded with Codex using GPT-6.2 Astra Medium.

## Quick Play

The shareware build includes the entire first episode, **Knee-Deep in the Dead**. [Build the UF2](#building) to get `firmware/presto-doom-doom1.uf2`. Once you have it, you can install it without Thonny or an SD card.

**This build overclocks the Presto to 250 MHz.** If you’d prefer to stick with the stock speed or your board restarts during play, use the [150 MHz build](#running-at-150-mhz).

1. Plug in the Qw/ST Pad and connect the Presto to your computer with a USB data cable.
2. Hold **BOOT**, tap **RESET**, then release **BOOT**. A drive named **RP2350** appears.
3. Copy `presto-doom-doom1.uf2` onto **RP2350**. The drive disappears as the board restarts.
4. Press **+**, choose **New Game** and press **A**. Or leave it running to watch the demo.

## Controls, sound and cheats

| Qw/ST Pad | What it does |
| --- | --- |
| D-pad | Move and turn, or navigate menus |
| A | Fire or select |
| B | Open a door, use a switch, or go back |
| X | Cycle to the next owned weapon |
| Y + left or right | Strafe |
| + | Open or close the menu |
| − | Pause or resume |

Music starts at **10%** and sound effects at **50%**. Under **Options → Sound Volume**, use left and right to adjust either slider. Press **A** on **Mute** to silence both. **Unmute** brings them back at your chosen levels.

The little speaker sounds better to me now. The mixer smooths out sharp peaks in the sound effects, and the 250 MHz DEMO1 run finished with **zero audio gaps**. You may still hear a little scratchiness when a demon goes down.

Want IDDQD? Start a game, open **Options → Cheats**, highlight **God Mode** and press **A**. You’re back in the game with the cheat applied. For IDKFA, choose **Arsenal and Keys**.

## Building

On macOS or Linux, put Git, Make, Python 3, a native C/C++ compiler, CMake 3.31.6 and Arm GNU Toolchain 13.3.Rel1 for `arm-none-eabi` on your PATH.

You’ll also need a separate font WAD with the matching `DBIGFONT` artwork for **Cheats** and **Mute/Unmute**. Save your copy as `build/font.wad` or set `PRESTO_MENU_FONT_WAD` to its path. The [build script](tools/build_demo.sh) checks the SHA-256 of the extracted artwork.

From the repository root, run these commands in one shell.

```sh
tools/fetch_sources.sh
make check check-pad
tools/build_display.sh
PRESTO_WHD= PRESTO_SYS_CLK_MHZ=250 tools/build_demo.sh
```

This fetches the pinned sources and shareware data, builds picotool and the display diagnostic, then creates **`firmware/presto-doom-doom1.uf2`** at **250 MHz** with full detail and chiptune music. The build checks the embedded game data and verifies every UF2 flash page.

**Built an older version?** If `cmp` reports that the engine patches differ, move `build/engine-presto` aside to keep any local edits. Run the last command again to recreate it. Leave your font and game files in place.

### Running at 150 MHz

After the setup above, run this to keep the same full detail and audio at the stock clock speed.

```sh
PRESTO_WHD= PRESTO_SYS_CLK_MHZ=150 tools/build_demo.sh
```

Flash `build/presto-doom-doom1-150mhz.uf2` using the same BOOT and RESET steps. Your 250 MHz UF2 stays in `firmware/`.

### Trying the faster graphics mode

Both modes target a 60 Hz display refresh. DOOM still runs its game logic at 35 ticks per second. To try the faster mode, run this after the standard build.

```sh
PRESTO_WHD= PRESTO_FAST_VIEW=1 tools/build_demo.sh
```

This draws the world and your weapon at 115 columns instead of 230. The menus and status bar stay sharp. Flash the UF2 named at the end of the build. It stays in `build/`, so you can switch back to full detail by flashing `firmware/presto-doom-doom1.uf2` again.

### Using your own DOOM.WAD

Want to play **The Shores of Hell**? Use the original PC **DOOM.WAD** from your copy of registered or Ultimate DOOM. The levels go into flash with the firmware, so copying the WAD to an SD card won’t install them.

After the shareware build, run these commands in the same shell. Replace `/absolute/path/to/DOOM.WAD` with the path to your file.

```sh
cmake -S tools/whd_gen -B build/converter -DCMAKE_BUILD_TYPE=Release
cmake --build build/converter --target whd_gen --parallel
(cd build/converter && ./whd_gen/whd_gen "/absolute/path/to/DOOM.WAD" doom.whd -no-super-tiny)
PRESTO_WHD="$PWD/build/converter/doom.whd" tools/build_demo.sh
```

Flash the private UF2 named in the build’s final output, then choose **New Game → The Shores of Hell** to try Episode 2. To switch back, flash the shareware UF2. The two editions use the same save slots, so use an empty slot if you want to keep your progress in both. Keep your retail WAD, converted WHD and any UF2 containing them private.

## Tests and diagnostics

The host tests include a display simulation that checks all 480 possible starting rows for a screen update. GitHub Actions runs the host tests with GCC and Clang and checks that the WAD converter builds.

For display troubleshooting, the build produces `build/device/presto_display_check.uf2`. Flash it to check the colour bars, then flash the game again to play. On stock Presto MicroPython, the SD-card check exercises touch, buttons, LEDs and speaker tones and writes its results to the card. [SD-card diagnostic](sd/presto_check.py)

## License

- Presto Doom is an independent, open-source port of DOOM for the Pimoroni Presto.
- DOOM-derived firmware is distributed under GNU GPL version 2. Project contributions retain their existing GPL-2.0-or-later permissions, and upstream later-version grants continue to apply. [GNU GPL v2](LICENSE) · [Third-party notices](THIRD_PARTY_NOTICES.md)
- The shareware game data belongs to id Software and has [separate terms](LICENSE-DOOM1.txt). Public UF2 releases are pending confirmation that both the converted game data and the separately supplied menu artwork can be redistributed.
- DOOM and its associated trademarks belong to their respective owners. This project is unaffiliated with id Software and Pimoroni and has no endorsement or support from either.
