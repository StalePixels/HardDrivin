# Map of the original

The original is `Hard Drivin'.dsk`, the +3 disk of the ZX Spectrum version. This page says where everything in it is and how the game works. `tools/map/map.json` has each item with its place in the file, and `tools/map/check.py` decodes them all.

Addresses are those of the running game. A word has its low byte first. A turn is 256 units, so an angle is one byte. x and z lie on the ground and y goes down: a smaller y is higher.

## The disk

It is a plain +3DOS disk of 9 sectors of 512 bytes to a track, with no protection. Each file starts with a header of 128 bytes.

| File | In memory | What it is |
|---|---|---|
| DISK, LOADER | | BASIC loaders |
| TRANSFER | 0x7530 | copies 0x8000-0xBFFF to RAM bank 3 |
| MUSIC.DAT | 0xC0C0 in bank 3 | the two tunes and their player |
| ENGINE | 0xEA60 in bank 3 | the sound of the engine |
| HARD.DAT | 0x5DC0-0xFF77 | the game, which starts at 0x8900 |

There is no loading screen. The first picture is the dashboard, which the game copies to the screen itself.

`tools/map/orig.py` gives these files as memory, with the place in the disk image of each byte.

## A pass

The main loop (0x9E34) has no pacing. One turn of it, a pass, takes from 0.07 to 0.42 s, by what is in view. The game's own clock counts five passes as one second (0xA3C1). All rates below are for one pass.

In this order:

1. The count of a crash goes down. From 0xFF it takes nine passes, then the replay runs.
2. The traffic moves (0xF910).
3. What is in view is found and drawn (0x9EA9). The search also finds the pieces of the track under the car, and cars that the car hits.
4. Off the road: its count and its message (0xA353). The clock (0xA38A). Messages (0xFD4E).
5. The score and the lap time (0xF476).
6. The keys (0xFE22), then the car (0xA423).
7. The fences (0xE92E).

## Numbers

Turns use signed bytes, where 127 stands for 1.

- **0xC52C** multiplies a signed byte by a signed word: `|a| * |n| / 128`, cut, with the sign put back. -128 counts as 0. A negative result leaves the carry set, and many sums after it take that carry in. So such a sum is 1 higher.
- **0x96B0, 0x96D9, 0x96E6, 0x96F3** multiply two signed bytes by the quarter squares at 0x9200: `T[a/2 - b/2 + b] - T[a/2 - b/2]`.
- **0x9300** has 127 * sine. **0x9400** has square roots: the index and the shift of the result depend on the size of the number (0x95B2).
- A sum of two bytes that leaves the range is negated (0xD506).

The rotation of a thing with pitch p, yaw w and roll r (0xD1D8), with s and c for sine and cosine:

| | x | y | z |
|---|---|---|---|
| to the right | cr cw | sp sw + cp cw sr | -cp sw + sp cw sr |
| | -sr | cr cp | cr sp |
| forward | sw cr | -sp cw + cp sw sr | cp cw + sp sw sr |

Pitch and roll are about the axes of the world, not of the car. Ground that rises to the east is a roll for a car at any yaw.

## The models

0x9700 has a pointer for each even type. Type t is the far version of a thing and t + 2 the near one, which shows when the thing is less than 0x0B00 deep in the view. The models are at 0xB232-0xC46E, one after the other.

| Bytes | What |
|---|---|
| 1 | radius |
| 1 | bit 7: flat, seen from above only. Bits 0-6: n. All sizes and the radius are doubled n - 1 times |
| 4 each, until a 0 | a group of corners: a byte of signs, then x, y, z as signed bytes |
| until a 0 | the parts |

A bit in the byte of signs makes one corner, in this order: bit 0 (x, y, z), 1 (-x, y, z), 3 (-x, -y, z), 2 (x, -y, z), 6 (x, -y, -z), 7 (-x, -y, -z), 5 (-x, y, -z), 4 (x, y, -z).

A part starts with a byte that has the number of its corners in bits 0-3, and then the corners, each as its number times 5. With bit 7 clear it is a face, and bits 4-6 are its pattern. It shows when its corners go clockwise on the screen. With bit 7 set it is a line from corner to corner, bits 4-5 are its colour, and with bit 6 it shows only when the face before it does.

A point is at `128 + 256 x / z`, `64 + 256 y / z` in a view of 256 x 128 pixels.

| Types | Thing |
|---|---|
| 00-0F | level road; 08-0F as a bridge |
| 10-17 | houses |
| 18 | barn |
| 1C | wall |
| 20-3F | road that rises or falls |
| 40-43 | a bank of earth |
| 44, 48 | the open bridge and the road before it |
| 4C, 50 | large ground where the two tracks part |
| 54-5F | level turns |
| 60-6B | banked turns |
| 6C | the loop |
| 70 | side of a hill |
| 74 | gantry |
| 78-97 | road signs |
| 98 | arrow |
| 9C | fence |
| A0 | the large sign at the junction |
| A4 | sign on a post |
| A8-BF | cars and trucks. B8 is the player's car, BC the champion's |

## The track

0xAA38 has the pieces, 8 bytes each: x, y, z as words, type, yaw. The byte 0x80 where the high byte of x would be ends the list. The three arrows at 0xAAD0-0xAAE7 get a y far below the ground in the race, and stand at the junction in the challenge.

A thing is in view when it is nearer than some 6400 units on each axis and inside the edges of the view. At most 18 things are kept. The list is ordered from far to near by depth. When one of two things is flat, the height decides, and the lower one comes first (0xA1DA).

## The ground under the car

A piece is under the car when both distances are inside its radius and a finer test agrees. Each piece found adds a height, a pitch and a roll to a list (0xEA3C).

- **Straight pieces**, types below 0x54 (0xEC0D): the way across is less than half the width (0xC499) and the way along less than half the length (0xC46F), by type / 4. Types 0x4C and 0x50 have no test across. Below 0x20 the ground is level: at the height of the piece below 0x08, at 0xFEC0 below 0x10, and at 0xD8F1 or 0xD8F0 above. From 0x20 on, 0xC4C3 has the rise and the height in the middle, and 0xEFA8 pitch and roll for each quarter turn of the yaw.
- **Turns**, types 0x54 to 0x6B (0xED3A): 0xFEB5 has half the angle and the radius. The car is inside the angle, 40 units more on each side, and within 240 of the radius. In a banked turn the height is `-(d * d - (r - 240)^2) / 8192` for the distance d from the middle, and grows or shrinks along types 0x64 and 0x68. 0xF010 has pitch and roll by eighths of a turn. The game takes the high byte of 4 r in the place of its low byte there, so the bank is up to 6 units lower than the formula says.
- **Under the loop** the ground is at 0xFE20 (0xEF6A).

Then the car takes the highest piece that is not more than 20 above it (0xA47A). A higher one is a wall: all three speeds turn round, and a part above 150 is a crash. The top and the foot of the stunts are no walls for a car that passes below.

A piece that the car stands on also counts for the gates. 0xEAF8 has the first piece of each gate, and the pointer at 0x91CC goes on when the car is on a piece between the next two. A gate gives 40 s more, and the line 50 s. When the seconds then pass 99, the game loses a minute: 0:58 and 50 s are 0:08. The large pieces at the junction set the pointer to the speed track or to the stunt track.

## The car

- **Engine.** Gas adds 500 to the rpm up to 8000, the brake takes 500 off. Nothing else changes them. The power is rpm / 256. It is halved with the automatic gears, and with the manual ones in gears 3 and 4. It is 0 above the top speed of the gear: 112, 224, 336, 448, and always 448 with the automatic.
- **Steering.** 30 for each pass, from -128 to 127. It stays where it is, and SPACE puts it at 0.
- **On the ground**, 80 above the piece. When it falls faster than 119 a pass, that is a crash. The forward force is the slope, twice 12 times the forward y, and the power, less 20 for the brake. Off the road all speeds are multiplied by 121 / 128. The car then goes where it points, and turns by `steering * min(speed, 30) / 128` eighths of a unit. A quarter of the pitch and roll of the ground is not taken: each pass takes half of what is left.
- **Slide.** A turn of 5 units or more in a pass, or of -5 or less, starts it. The car then keeps its direction until 125 / 128 of its real speed is less than its forward speed.
- **In the air** when it is more than 30 above its place on the ground. It falls 12 more each pass.
- **The loop.** At its foot, with speed 80 or more and nearly straight, the car goes on the path from 0x7C12. With less than 211 it leaves it upside down.
- **Other cars.** Within 100 across, 100 up and 300 ahead is a crash, and the speeds turn round.
- **Fences.** 0xE986 has rectangles on the ground. A level car inside one has crashed.

After a crash and its replay, and after 10 s off the road, the car starts again at the last gate, 200 above the ground. At the gates of the five numbers from 0xEA13 on, 4 bytes apart, the piece lies the other way, and the car is turned round.

## The race

- 2 minutes at first. The clock stands until the key is turned: any rpm, or 10 s.
- The score grows by the speed in each pass on the road. The speed is corrected to decimal digits first, byte by byte. A speed below zero, as after a crash with another car, so gives thousands of points.
- A lap below the best time (0x964B, 2:00.00 at first) makes the game end with the challenge.
- The four cars that come from the other side go at half their speed for the first 20 passes.
- During the count before the start, the cars of the other side face backwards.

**The challenge** (0xFB9D) is one lap against the champion, a car on the path at 0x6D60 with one node for 4 passes. Its time is at 0x961B. A crash or 10 s off the road ends it. A lap that is faster becomes the champion's path and time, and the best time is that time and 5 s. After a lost one, the best time gets one second, and by a fault also one minute.

**The traffic** goes round the path at 0x7282, 9 bytes a node: x, y, z, pitch, yaw, roll. 0x900A has 16 bytes for each of the 13 cars: node, phase, speed, type, lane. The phase goes up by the speed, and a car is between two nodes by quarters. With speed 0xC0 it goes back a quarter in each pass.

**The replay** (0xF5D5) shows the last 50 records of the car and of what was near it, from 400, -150, -1200 beside the car at yaw -13.

**The tour** (0x6922) shows the map with one of three texts, then 100 passes from above the first car of the traffic.

## Controls

| Key | |
|---|---|
| Q, A | gas, brake |
| O, P | steer |
| SPACE | steer straight |
| W, S | next and last gear |
| 0 | ends a replay; off the road, back to the last gate |

A joystick steers, with up for gas and down for the brake. With fire they change the gear.

## Pictures and letters

| Address | What |
|---|---|
| 0x8000 | the dashboard, 256 x 64 in the order of the screen. Attributes at 0x8800 |
| 0x9800 | the mountains, 256 x 32. They go round eight times in a full turn, and show only when the car is level |
| 0x6022 | the map of the track, 256 x 72: 8 rows of pixels of 6 rows of letters, then 8 of 3 |
| 0xF2CF | the wheel, 80 x 32. Attributes at 0xF40F |
| 0xDF58 | small letters, 4 x 8, two rows in a byte with the upper one in the low half |
| 0xE030 | large letters, 8 x 8 |

A text has 0-9, then 10-35 for A to Z, 36 for a space, and bit 7 in its last letter. The needles are lines of 15 pixels from 100, 32 and 156, 32 in the dashboard, at the angles `rpm / 32 + 0x50` and `speed / 2 + 0x60`. The steering marker is two pixels in rows 9 and 10.

## Sound

| Sound | When | How |
|---|---|---|
| tune 1 | title | until a key, then 127 frames quieter and quieter |
| tune 0 | before the challenge | the same |
| engine | in the race | three square tones at full volume when the rpm are not 0: periods 0x14E6 - 2 * speed, then 90 and 50 more |

A crash has no sound of its own. The replay is silent.

The player (0xC261) runs 50 times a second. 0xC821 has three order lists for each tune. In an order list, a byte below 0x80 is a pattern, 0x80-0xBF says how often the next one plays, 0xC0-0xC7 gives an instrument a number, 0xFE changes the pitch, and 0xFF ends it. 0xC7DB has the low bytes of the places of the 35 patterns, and then the high ones. In a pattern, a note is a byte below 0x7E and a length, 0x7F is a rest, 0x7E a period, 0x80-0x87 chooses an instrument, 0x88-0xBF a chord, and 0xFF ends it. An instrument has 10 bytes from 0xC907 on: attack, decay, level, release, peak, wait, swing, slide (2) and bits for tone and noise. A chord has 8 bytes from 0xC9BD on.
