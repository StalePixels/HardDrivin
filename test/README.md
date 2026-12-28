# Tests

Each one is a Python program that ends with 0 when all is equal, and prints what differs. They need the original in `original/`, and a C compiler for this computer.

| Test | What it compares |
|---|---|
| `../tools/map/check.py` | the map with the disk: every item decodes, and every pointer leads to one |
| `rules/run.py [SEED ...]` | the rules with the original's own code in a Z80 core, for each pass of 40 races |
| `tunes/run.py` | the two tunes with the original's player, by the registers of the AY |

`view/look.py OUT.png 'x y z pitch yaw roll' ...` draws places of the track with the same source as the game, for a look at colours and shapes.

`next/look.sh NAME SECONDS PROBE` is one run on an emulated Next, started from NextZXOS, with a Lua probe. It needs:

| Variable | What it is |
|---|---|
| `HD_HARNESS` | the folder of pinesy-harness |
| `PINESY_HARNESS_IMAGES` | a folder for the SD card images, outside the project |
| `HD_BUILD` | `release`, or `debug` |
| `HD_HZ` | 60 for a display of 60 Hz |
| `HD_DISK` | `no`: the original is not on the card |
| `HD_NET` | `yes`: with the network, at real speed. A test of the download needs it |

| Probe | What it does |
|---|---|
| `next/play.lua` | goes through the pages, then presses keys, writes state and takes pictures at given times of the race |
| `next/lap.lua` | drives along the path of the traffic, from any node of it |
| `next/costs.lua` | measures the parts of a picture in lines of the display |

After a change, run the tests of what changed.
