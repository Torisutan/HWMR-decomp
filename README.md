# HWMR-decomp

A work-in-progress decompilation of **Hot Wheels Micro Racers** for Windows (`HotWheels.exe`, UDS / Mattel Interactive,
linked 25 January 2000, built with MSVC 6.0 SP3 / DirectX 7): C and C++ source whose goal is byte-identical output from
the original compiler, function by function.

**This repository contains no files of the game.** You need your own legally obtained copy, plus the original
toolchain, to build or verify anything. Executables, game data, toolchains and SDKs are deliberately excluded.

The source links to a complete `HotWheels.exe` that runs with the data of the original game. Tested so far: the menu and
part of a race on the first track (software renderer, one player). Not tested yet: a race to its end, the other tracks,
two players, Direct3D and the higher resolutions.

**SDL port:** [hwmr-sdl](https://github.com/Torisutan/hwmr-sdl), the platform independent port based on this decompilation.

## Layout

| Path | What |
|---|---|
| `src/`, `include/` | the reconstruction |
| `config/functions.csv` | candidate list of the functions in the exe |
| `config/progress.csv` | every written function: address, file, size, byte-identical or not |
| `config/symbols.csv`, `config/library.csv` | functions without source here, with the evidence for each name; the C runtime |
| `tools/` | compile, compare, audit, link |
| `BUGS.md` | bugs of the original game, which the source keeps |

<!-- STATUS:BEGIN -->
## Progress

*Generated from `config/progress.csv` by `tools/render_readme.py`.*

Byte-identical: **89.8 %** of the written code bytes `##########################....`  
Byte-identical: **97.2 %** of the written functions `#############################.`

| Stage | Functions | Code bytes |
|---|---:|---:|
| Byte-identical with the original | 694 (97.2 %) | 292,644 (89.8 %) |
| Written, not yet byte-identical | 20 | 33,248 |
| **Written in total** | **714** | **325,892** |

Not written: 48 entries of `config/functions.csv` that are no functions of the game: empty or constant functions
without a caller, code that the compiler makes by itself (start-up functions, destructors), import thunks and a jump table.

<details><summary>Per source file</summary>

| Source file | Functions byte-identical | Bytes byte-identical |
|---|---:|---:|
| `src/ai.cpp` | 3/3 | 100.0 % |
| `src/anim.c` | 23/23 | 100.0 % |
| `src/body.c` | 12/12 | 100.0 % |
| `src/camera.c` | 17/17 | 100.0 % |
| `src/carfx.cpp` | 7/7 | 100.0 % |
| `src/cars.c` | 12/12 | 100.0 % |
| `src/cd.cpp` | 10/10 | 100.0 % |
| `src/cheats.cpp` | 6/6 | 100.0 % |
| `src/clipped.cpp` | 12/13 | 84.7 % |
| `src/collide.c` | 10/12 | 51.7 % |
| `src/coord.cpp` | 2/2 | 100.0 % |
| `src/d3d.cpp` | 23/23 | 100.0 % |
| `src/ddraw.cpp` | 34/34 | 100.0 % |
| `src/debug.c` | 5/5 | 100.0 % |
| `src/drawtri.cpp` | 7/7 | 100.0 % |
| `src/file.c` | 17/17 | 100.0 % |
| `src/forces.c` | 21/23 | 92.7 % |
| `src/game.cpp` | 12/13 | 95.7 % |
| `src/gte.c` | 12/12 | 100.0 % |
| `src/input.cpp` | 9/9 | 100.0 % |
| `src/libgpu.cpp` | 9/9 | 100.0 % |
| `src/light.c` | 9/9 | 100.0 % |
| `src/lines.c` | 6/6 | 100.0 % |
| `src/list0.cpp` | 4/4 | 100.0 % |
| `src/list1.cpp` | 4/5 | 68.1 % |
| `src/list2.cpp` | 5/5 | 100.0 % |
| `src/lod.cpp` | 1/1 | 100.0 % |
| `src/lodlist.cpp` | 5/5 | 100.0 % |
| `src/lodmake.cpp` | 5/5 | 100.0 % |
| `src/main.cpp` | 8/8 | 100.0 % |
| `src/mem.c` | 8/8 | 100.0 % |
| `src/menu.cpp` | 8/8 | 100.0 % |
| `src/menuitem.cpp` | 44/44 | 100.0 % |
| `src/menulist.cpp` | 6/6 | 100.0 % |
| `src/menusprites.cpp` | 6/7 | 57.2 % |
| `src/model.cpp` | 3/3 | 100.0 % |
| `src/options.cpp` | 5/5 | 100.0 % |
| `src/particles.c` | 8/10 | 37.9 % |
| `src/physics.c` | 19/20 | 78.0 % |
| `src/pictures.cpp` | 11/11 | 100.0 % |
| `src/polylist.cpp` | 1/1 | 100.0 % |
| `src/race.cpp` | 31/31 | 100.0 % |
| `src/records.cpp` | 8/8 | 100.0 % |
| `src/render.cpp` | 1/1 | 100.0 % |
| `src/root.c` | 2/2 | 100.0 % |
| `src/scene.cpp` | 1/1 | 100.0 % |
| `src/screenshot.cpp` | 5/6 | 76.5 % |
| `src/shadow.c` | 8/9 | 89.9 % |
| `src/shape.c` | 25/25 | 100.0 % |
| `src/shards.cpp` | 9/9 | 100.0 % |
| `src/shockwave.cpp` | 13/16 | 34.6 % |
| `src/skid.c` | 6/6 | 100.0 % |
| `src/sound.cpp` | 17/18 | 88.3 % |
| `src/span.asm` | 6/6 | 100.0 % |
| `src/stars.cpp` | 13/13 | 100.0 % |
| `src/syserr.cpp` | 1/1 | 100.0 % |
| `src/text.c` | 11/11 | 100.0 % |
| `src/texture.cpp` | 16/17 | 89.5 % |
| `src/title.cpp` | 3/3 | 100.0 % |
| `src/trails.cpp` | 12/12 | 100.0 % |
| `src/tree.c` | 35/35 | 100.0 % |
| `src/trig.c` | 2/3 | 34.5 % |
| `src/vehicle.c` | 5/5 | 100.0 % |
| `src/view.c` | 6/7 | 39.2 % |
| `src/wall.c` | 19/19 | 100.0 % |
| `src/wavread.cpp` | 10/10 | 100.0 % |

</details>
<!-- STATUS:END -->

## Building and verifying

Windows and Python 3.8 or later. Put these in place (all of them are ignored by git):

| Path | What |
|---|---|
| `orig/HotWheels.exe` | your copy, SHA-1 `fde8ccf6299e73d524ae7ab0d7c05536d2a703ad` |
| `tools/msvc6.3/` | Visual C++ 6.0 SP3: `Bin` (with `c2.dll` 12.00.8447 and `ml.exe`) and `Include` |
| `tools/msvc600_sp3/VC98/Lib/` | the libraries of Visual C++ 6.0 SP3 |
| `tools/dx7sdk/include/`, `tools/dx7sdk/lib/` | the DirectX 7 SDK |

    python tools/match.py            compile everything and compare it with the original
    python tools/match.py -d FILE    one file, with a disassembly diff (needs capstone)
    python tools/match_asm.py        the same for the assembler module
    python tools/audit_raw.py        no inline asm, hard-coded addresses or byte-offset casts
    python tools/check_data.py       compare the variables of the linked exe with the original (after build.py)
    python tools/build.py            link build/HotWheels.exe
    python tools/ledger.py           refresh config/progress.csv
    python tools/render_readme.py    refresh the progress section above
    python tools/explore/emu.py      run original and rebuilt functions in an emulator and compare (needs unicorn, capstone)

## Method in one paragraph

Each function is rebuilt in C or C++, compiled with the original MSVC 6.0 SP3 compiler and compared with the retail
binary byte for byte. A function counts as done only when it is byte-identical **and** written with real structs, classes
and members: no inline assembly, no hard-coded addresses, no raw offset arithmetic. One function whose original is inline
assembly is the exception, and so is `src/span.asm`, which is an assembler module in the original as well. Functions
that do not match yet are also run against the original in an emulator to find real mistakes. There are no debug symbols
for this game: names come from strings in the exe, from the PlayStation and DirectX APIs that it uses, and otherwise from
what the code does. Most names, and the division into source files, are therefore inferred.

## License

All rights reserved. See `LICENSE`. Hot Wheels is a trademark of Mattel, Inc.; this project is not affiliated with or
endorsed by Mattel or the game's developers.
