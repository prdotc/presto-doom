# Presto Doom

**Can it run DOOM? Hell yea, the Presto can!** Plug in the Qw/ST Pad, hear the shotgun through the built-in speaker, watch the rear LEDs go red when you get shot, turn on God Mode through the Options menu and play DOOM across the entire square screen.

[![DOOM running on a Pimoroni Presto with the Qw/ST Pad connected](images/presto-doom.jpg)](https://youtu.be/rSuziINoNgs)

[Watch Presto Doom gameplay on YouTube](https://youtu.be/rSuziINoNgs)

- Native C and C++ DOOM port for the Presto’s RP2350B.
- Builds on Graham Sanderson’s embedded port of Chocolate Doom. [rp2040-doom](https://github.com/kilograham/rp2040-doom)
- Uses the Presto’s square display, Qw/ST Pad, built-in speaker and rear ambient lighting.
- Firmware and game data fit together in flash. Once it’s installed, all you need is USB power and the pad.
- Frame rate averaged **23.2 FPS at 150 MHz** in my DEMO1 test on the Presto. I’d like to get that up to 30 FPS.

I coded this Presto port with Codex using Astra 6.2.

## Quick Play

The shareware UF2 contains DOOM’s first episode, **Knee-Deep in the Dead**. Use the playable file named `presto-doom-doom1.uf2`. If you’re starting from a source checkout, the [build steps](#building) put it in `firmware/`.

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

Want IDDQD? Start a game, open **Options → Cheats**, highlight **God Mode** and press **A**. You’re back in the game with the cheat applied. For IDKFA, choose **Arsenal and Keys**.

## Building

On macOS or Linux, put Git, Make, Python 3, a native C/C++ compiler, CMake 3.31.6 and Arm GNU Toolchain 13.3.Rel1 for `arm-none-eabi` on your PATH. Supply the menu artwork as `build/font.wad`, or set `PRESTO_MENU_FONT_WAD` to the path of your copy. The build checks its `DBIGFONT` glyphs against the lettering used for Cheats. From the repository root, run these commands in one shell.

```sh
tools/fetch_sources.sh
tools/build_display.sh
export PRESTO_TIMING_DMA=1 PRESTO_PIEZO_GAIN=1
tools/build_demo.sh
```

This fetches the pinned sources, builds picotool and the display diagnostic, and creates **`firmware/presto-doom-doom1.uf2`** with the shareware episode. The build checks the embedded game data and verifies every UF2 flash page.

### Using your own DOOM.WAD

Want to play **The Shores of Hell**? Use the original PC **DOOM.WAD** from your copy of registered or Ultimate DOOM. The levels go into flash with the firmware, so copying the WAD to an SD card won’t install them.

After the shareware build, run these commands in the same shell. Replace `/absolute/path/to/DOOM.WAD` with the path to your file.

```sh
cmake -S tools/whd_gen -B build/converter -DCMAKE_BUILD_TYPE=Release
cmake --build build/converter --target whd_gen --parallel
(cd build/converter && ./whd_gen/whd_gen "/absolute/path/to/DOOM.WAD" doom.whd -no-super-tiny)
PRESTO_WHD="$PWD/build/converter/doom.whd" tools/build_demo.sh
```

Flash the private UF2 named in the build’s final output, then choose **New Game → The Shores of Hell** to try Episode 2. To switch back, flash the shareware UF2. Keep your retail WAD, converted WHD and any UF2 containing them private.

## Tests and diagnostics

Run `make check check-pad` after fetching the sources. GitHub Actions runs the host tests with GCC and Clang and checks that the WAD converter builds.

For display troubleshooting, the build produces `build/device/presto_display_check.uf2`. Flash it to check the colour bars, then flash the game again to play. On stock Presto MicroPython, the SD-card check exercises touch, buttons, LEDs and speaker tones and writes its results to the card. [SD-card diagnostic](sd/presto_check.py)

## License

- Presto Doom is an independent, open-source port of DOOM for the Pimoroni Presto.
- DOOM-derived firmware is distributed under GNU GPL version 2. Project contributions retain their existing GPL-2.0-or-later permissions, and upstream later-version grants continue to apply. [GNU GPL v2](LICENSE) · [Third-party notices](THIRD_PARTY_NOTICES.md)
- The shareware game data belongs to id Software and has separate terms. The firmware embeds a converted copy. Public binary releases are pending confirmation that the conversion can be redistributed. [Shareware terms and redistribution correspondence](LICENSE-DOOM1.txt)
- DOOM and its associated trademarks belong to their respective owners. This project is unaffiliated with id Software and Pimoroni and has no endorsement or support from either.
