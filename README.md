# ORNcult

**Thunder Force II for Windows x64** · An unofficial native recompilation of the 1988 Sharp X68000 game by [yeiben99](https://github.com/yeiben99).

**[Download the Windows launcher](https://github.com/yeiben99/ORNcult/releases/latest/download/ORNcult-Windows-x64.zip)** · [Releases and checksums](https://github.com/yeiben99/ORNcult/releases) · [Controls](#controls) · [Build the launcher](#build-the-launcher)

Fly across six overhead maps and five side-scrolling stages. Take the original route through all eleven stages, play either view on a single credit, or practice with a live radar, rewind and adjustable assists.

![Overhead mission with the live radar, four bases and equipment display](docs/overhead.png)

## First launch

**Required X68000 disks** — Use both images of the 1988 Sharp X68000 release. Each file is **1,261,824 bytes** including the DIM header.

| Disk | Reference filename |
| --- | --- |
| 1 | `Thunder Force II (1988)(Technosoft)(Disk 1 of 2).dim` |
| 2 | `Thunder Force II (1988)(Technosoft)(Disk 2 of 2).dim` |

The launcher checks the contents by SHA-256, so your filenames can differ. The optional Mega Drive / Genesis ROM only unlocks an extra soundtrack. You still need both DIM files for the first installation.

1. Extract the ZIP to a writable folder on a Windows 10 or 11 x64 PC. Open **Launcher.exe**.
2. Drop **both original Thunder Force II X68000 DIM files** onto the window, together or one at a time. Either order works. You can also click the disks.
3. Choose **Install and play**. Allow a few minutes for the first build. Keep the launcher open while it compiles the game and records the two short tutorials.
4. Next time, choose **Play**. Disk swaps are automatic. The original boot sequence can be skipped.

**Setup works offline.** The launcher contains the compiler, Python runtime, libraries, fonts, translations, manual and press illustrations. It needs no separate compiler installation, emulator or system ROM. Your game disks stay on your computer. The download contains no DIM images, cartridge ROM, game executable or music.

**Updating an existing installation** — Close the game and launcher. Replace `Launcher.exe` in the same folder and choose **Install and play**. The launcher rebuilds the game using your existing `disks.bin` and keeps your settings and rankings.

<details>
<summary>Launcher and disk checksums</summary>

![The two disk slots before installation](docs/launcher.png)

SHA-256 checksums for the two complete DIM files

```text
Disk 1  4987bcfd96a5c2dfe44b877cef7383cd66ce78da8349d64bc45e39ddb769cba7
Disk 2  24eb5ea065862c23dde3a0a0f89709e34c19b5508c92661728f069bc8c699d8b
```

The launcher validates the contents, strips the DIM headers and creates `disks.bin` locally. A matching `CGROM.DAT` beside either disk or the launcher is optional. Fusion Pixel supplies Japanese text without it.

If setup fails, check folder permissions, available space and `build.log`. Keep your DIM files. Back up `settings.ini`, `rankings.txt` and, if used, `megadrive.ini` before moving the installation. The last file records a local ROM path.

</details>

## Choose a preset

Highlight **Game Start** and press left or right. The side panel previews each preset. **Light Assists** is highlighted on first launch. Starting a game saves your choice. The original difficulty and shot settings live in **Configuration Mode**.

| Preset | Starting setup |
| --- | --- |
| Original | Centered playfield, original HUD, no assists or rewind |
| Light Assists | External HUD, base radar, target arrow, extra life progress, boss HP and rewind |
| Enhanced | EX HUD, all base distances, waves, light zone tint, pickup guidance, rank changes, entry warnings and precision movement |
| Relaxed | EX HUD, filled hitboxes, infinite lives and all weapons. Zone tint starts off |

Pause to adjust the minimap, action screen and side panel independently. The default **4:3** picture can be changed to 1:1, 7:5 or 3:2 while the surrounding layout stays in place. Adjust scanlines, mask and curvature separately.

## How to play

**Overhead** — Pick any of the four bases. Line up with the core and fire just before flying over it. The same button fires forward and drops a bomb. Ground targets count toward the next capsule. Shoot the capsule, then fly over the item.

**Side view** — Watch the terrain, shoot the carriers and survive until the boss. The side radar shows the route, upcoming items and stage progress. Midboss and boss gauges show their remaining health.

**Extra Modes** — Play 1CC across all eleven stages, just the five side stages or just the six overhead stages. Each route has a separate local top ten. Runs use Normal difficulty and three starting ships. Continues, assists, rewind and cheats are disabled.

**Extras** — Browse the controller diagrams, illustrated pilot's guide, cut content journal, interactive rank calculator, opening and ending, interviews and [Japanese press archive](HISTORY.md). The unused Fire Serpent encounter repeats until you leave the simulation or run out of lives.

The launcher and game support English, Japanese, Spanish, French, Italian, German, Simplified Chinese, Traditional Chinese, Korean and Brazilian Portuguese.

## Controls

| Action | Keyboard | Xbox |
| --- | --- | --- |
| Move | Arrow keys | D-pad or left stick |
| Confirm | Z or Enter | A |
| Fire using the original shot setting | Z or Enter | X |
| Hold for autofire | Space | A |
| Switch weapon | X | B |
| Pause or resume | P | Menu |
| Original map | M | View |
| Cycle base targets | Tab | RB |
| Select base A–D | 1–4 | |
| Change side radar zoom | Q / E | RT |
| Hold for up to 10 seconds of rewind | R | LT |
| Hold for half-speed movement | Shift | LB |
| Cycle HUD | F4 | Y |
| Toggle assists / cycle hitboxes | F2 / F3 | Pause menu |
| Fullscreen | Alt+Enter or F11 | |

See **Extras → Controls** for PlayStation and Switch layouts. The original map is available on stages 01, 03, 05, 07 and 09. Practice tools include an eleven-stage selector and a pause menu shortcut to the title.

## Optional Mega Drive soundtrack

Add your own uncompressed **Thunder Force II** Mega Drive or Genesis ROM in the launcher. Supported cartridge data is 512 KiB from Japan or USA/Europe, including byte-swapped and SMD formats. The launcher checks the contents and remembers the file location.

Select **Pause → Audio → Soundtrack** in the game. The Mega Drive option uses the Direct output profile. Effects and voices stay on the X68000 sound system. The Sharp soundtrack remains available without the optional ROM.

## How it works

The build translates the boot block and main program from disk 1 into x64 assembly. The decoder resolves the 68000 operands during setup and links the generated code to native C++ operations. The runtime implements the hardware services, video layers, disk reads and sound devices used by this game.

Timing and video priorities are approximations. The program uses a fixed frame budget and composes video once per frame. Raster effects, transparency and the FM/ADPCM balance can differ from original hardware.

## Build the launcher

This section is for developers. The [Windows release](https://github.com/yeiben99/ORNcult/releases/latest) already includes the build tools needed by players.

Use Python 3.11 or later and MSYS2 UCRT64 with GCC 15 or later, windres, SDL2 and libwebp. Put the UCRT64 bin directory first on PATH or set `MINGW_BIN` to it. Save the two upstream archives listed in [tools.lock](launcher/tools.lock) as `build/offline/compiler.zip` and `build/offline/python.zip`. The packaging script verifies both SHA-256 hashes before use.

```powershell
python -B launcher/release.py
```

The ZIP and SHA-256 file are written to `build/release`. Building the launcher does not need game data. Launch it and select your two disks to build the private game locally.

## Credits

Windows port and launcher by **[yeiben99](https://github.com/yeiben99)**. Original Thunder Force II by **Tecno Soft**. This independent fan project builds on [MelusinaSTG](https://github.com/yeiben99/MelusinaSTG).

The launcher icon uses the red II from the title screen. The game icon shows the fighter from the X68000 opening. Both graphics are from the first disk.

The thirteen magazine details come from *Micom BASIC Magazine*, November 1988, pp. 294–295 and December 1988, p. 297. Game images and magazine material belong to their respective owners.

Thanks to the authors of [ymfm](vendor/LICENSE), [Chips Z80](vendor/z80.h), [Fusion Pixel](i18n/Fusion-Pixel-LICENSE.txt), SDL2, libwebp, LLVM-MinGW, winpthreads and Python. The Windows ZIP includes their license notices.
