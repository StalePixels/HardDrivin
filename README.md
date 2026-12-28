# Hard Drivin'

The 1989 driving simulator in its Domark version for the ZX Spectrum, enhanced for the ZX Spectrum Next with [SPO/OGE](https://github.com/StalePixels/SPOOGE): the same car, track and rules, in 256 colours, at some 20 pictures a second where the original showed six.

The program has nothing of the original in it. It reads the track, the models, the texts and the music from your own copy of the disk.

<img src="docs/screenshots/1-start.png" width="256" height="192" alt="The start of the race: two cars ahead, and the gantry with the sign to the speed track and the stunt track"> <img src="docs/screenshots/2-loop.png" width="256" height="192" alt="The loop of the stunt track, straight ahead"> <img src="docs/screenshots/3-barn.png" width="256" height="192" alt="The barn at the junction, with a car on the road before it">

## Get the game

The game is on SPUN, the Next's package manager: [Hard Drivin' Enhancer](https://spun.nextbestnetwork.com/catalogue/ipi0qk). On a Next with SPUN:

```
.spun get ipi0qk
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/ipi0qk/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/hard_drivin](https://www.stalepixels.com/dev/spooge/hard_drivin/).

## What you need

- A ZX Spectrum Next. 1 MB is enough.
- `Hard Drivin'.dsk`, the +3 disk, 194816 bytes. Put it in the folder of the NEX on the SD card. Without it, a Next with WiFi downloads it at the first start.

Start `HardDrivin.nex` from the browser.

## Play

A key leaves the title. Then choose the controls with 1 to 5, and the side of the road with L or R. The map and the tour of the track show until you press a key. O and P choose the gears, and Q turns the key.

| Key | |
|---|---|
| Q | gas |
| A | brake |
| O, P | steer |
| SPACE | steer straight |
| W, S | next and last gear, with the stick |
| 0 | end a replay, or go back to the road |

The wheel stays where you leave it, so SPACE is a key to know. With a joystick, up is the gas and down the brake, and with fire they change the gear.

You have two minutes. The line and some gates on the way give you more. You can be off the road for ten seconds. Drive a lap faster than the time on the dashboard, and at the end you race against the champion on the stunt track.

## Build

You need Docker, git, make and Python 3.9 or later. After a clone, `git submodule update --init`.

```
make release    build/release/HardDrivin.nex
make            build/debug/HardDrivin.nex
```

The build does not need the original. The tools and the tests do: put it in `original/`, which git ignores.

[docs/map.md](docs/map.md) describes the original, and [AGENTS.md](AGENTS.md) how this program works.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).

`test/z80` is a Z80 core for the tests, Copyright (c) 2019 Nicolas Allemand, under the MIT licence in its folder. It is not in the program.
