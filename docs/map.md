# Map of the original

Match Day for the 48K Spectrum, as the tape image `Match Day.tzx` has it. `tools/map/map.json` lists every item with its place. `tools/map/check.py` decodes them all, and names the bytes that are in none. `tools/map/items.py` writes the list, with the code that `tools/map/follow.py` finds from its entry points.

Addresses are those of the running game, in hexadecimal. Other numbers are decimal, or have 0x.

## The tape

A BASIC program with Speedlock 1, then three long blocks. The checksum at the end of each is not counted here.

| Place in the file | Length | What |
|---|---|---|
| 1934 | 6912 | the loading screen, plain |
| 8984 | 36000 | the game |
| 45122 | 4985 | the rest of the game |

Every byte of the game is XORed with 0x78. The loader puts it in memory and moves parts of it:

| Address | From |
|---|---|
| 5B00 to BDAD | 832 bytes into the game, 25262 bytes |
| C3AE to EA5F | after that |
| EA60 to EC85 | the first 550 bytes of the game |
| EC86 to FFFE | the rest |

`tools/map/orig.py` does the same. The last step is code at C3AE. It moves the part at 5B00, waits for a key on the loading screen, shows the trophy (B4FC) for 11.7 seconds, and goes to the first menu, at 71F6. Bytes in no item: tones and pulses of the tape between the blocks, zeros in front of the part at 5B00, 12 bytes after the note table, the code at C3AE, 112 bytes after the last figure, and zeros at the end.

## Pictures

One bit for each pixel, the top row first, with no mask. The original XORs them on the screen.

| Address | What |
|---|---|
| C460 | 114 figures of 16x28, 56 bytes each |
| DDC0 | 18 upper halves with the arms up, 16x18, 36 bytes each |
| E048 | the crowd: 3 pictures of 32x24, then the same moved by 2, 4 and 6 pixels |
| E4C8 | the dial of the clock: 10 pictures of 16x16 |
| A8A1 | digits of the clock, 8x8 |
| 7688 | small digits, two in 8 pixels |
| 5B00 | the keys and arrows of the menus, two of 8x8 each |
| 662C | the pictures of the controls, 16x16 |
| 5CCF | the letters, from code 0x20: 4 bytes each |
| B54A | the trophy with the names of the authors, packed |
| A108 | the ball and its shadow, at four places in 2 bytes |

A letter is 6 rows of 5 bits, one after the other. The bit after them moves the letter one line down. Letters are 6 pixels apart.

Figures: `8 * direction + step` for a man who runs, `0x40 + direction` for one who stands. 0x49 is a keeper who waits, and 0x4A to 0x5D are dives in two halves of 16 pixels. The keeper on the right has the same from 0x5E on, 22 higher and with the halves the other way round. With his arms up a man has an upper half over rows 14 to 27 of his figure: `direction` or `8 + direction` in turn, or 16 and 17.

A figure is 8 pixels to the left of the place of the man, and its last line is 40 lines below his y.

The trophy: 2 bytes for the place, 2 for the count, then a byte for each run. The low 6 bits are a length less 1. Bit 7 set: the value is 0, or 255 when bit 6 is set. Only bit 6: one byte many times. None: plain bytes. The order is that of the screen, and the colours follow the pixels.

The pitch has no picture. The game draws lines when it scrolls. The pitch is 1024 pixels wide, and the right half is the left one mirrored: x becomes 1021 - x.

| Line | From | To |
|---|---|---|
| the far side | y 55, x 144 | the middle |
| the near side | y 184, x 15 | the middle |
| the goal line | 144, 55 | 15, 184 |
| the penalty area | y 71 from 128 to 213, y 160 from 39 to 168 | |
| the goal area | y 79 from 120 to 153, y 144 from 55 to 104 | |
| the posts | x 74, y 85 to 124 | x 106, y 61 to 92 |

## Texts

A CALL to 5C81 has its text after it. Bit 7 ends a text. Codes below 0x20:

| Code | Then | |
|---|---|---|
| 00 | | nothing. With bit 7 it is the end |
| 01 | n | the two halves of picture n at 5B00, then 24 pixels further |
| 04 | x, y | moves by x and y. A carry from x goes to y |
| 05 | n | the text at entry n of the table at 5FDE |
| 0D | | the start of the next line |
| 10 | colour | |
| 11 | | the colour at 5B63 |
| 16 | x, y | a place |
| 17 | x | moves to the right |

A text that is printed a second time goes away again.

## Controls

The menus know ENTER, SPACE, SYMBOL SHIFT and CAPS SHIFT. A key that stays down comes again after 20 frames, then after each 10.

| | Left | Right | Down | Up | Kick | Pause |
|---|---|---|---|---|---|---|
| Player 1 | Q | W | L | P | C | CAPS SHIFT |
| Player 2 | O | P | A | Q | N | SPACE |

Player 1 starts with a Kempston joystick. The names are at 670D and the ports at 671B. The two pause keys together, with no other key, make a pause. The menu offers eight joysticks: the two of Interface II, Kempston, cursor keys, DK'tronics, Fuller and two of Trickstick.

The keys of a match are one byte with 0 for a key that is down: bit 0 kick, 1 up, 2 down, 3 right, 4 left. The game reads them at every third interrupt.

## A pass

The main loop is at 817F. Nothing paces it. In T-states:

| | |
|---|---|
| each pass | 28350 |
| when it scrolls | 38000 more |
| each man that moves | 2540 |
| each man that it draws | 548, and 9000 more when he is in view |
| a ball in the air | 7700 |

So there are some 25 passes in a second. A sound takes half of the time while it plays.

1. A counter goes from 9 down to 0. In the passes 8, 6, 4 and 2 and 0 all sixteen men move, in turn from the first to the last and from the last to the first. In 2 and 0 the one with the ball does not, but he moves in pass 1.
2. The ball, the scroll, the plan, and where the ball will go to.
3. The crowd and the men are drawn.

The scroll goes 2 pixels in a pass. It starts when the ball is less than 88 or at least 168 from the left side of the screen, or 100 and 156 when a man has it, and goes on until the ball is between 100 and 156. It is 0 to 768, and 384 at a kick-off.

## Men

There are 17 records of 27 bytes at B4FC: eight men for each team, and one for the second half of a keeper who dives. The first man of a team is its keeper.

| Byte | |
|---|---|
| 0 | bit 0 arms up, 2 something was in his way, 3 he goes round it, 4 keeper, 7 he may be below the pitch |
| 1 | direction: 0 left, 1 left and down, 2 down, and on to 7 left and up |
| 3 | figure |
| 5, 6, 7 | x and y |
| 14, 15 | the colours of his shirt and of the rest |
| 16 | upper half |
| 19 | number, 0 to 7, and 0x80 to 0x87 |
| 24 | passes that he still goes round something |
| 25 | bit 0 a dive, 1 its first part, 6 he waits to come on |
| 26 | a counter |

A step is 2 in x and 1 in y. A man stops when another one is less than 9 to his right or up to 8 to his left, and up to 4 lines away, but only when both are in the same of 32 parts of the pitch. He then turns away for 10 passes: one direction further or back. The way changes after a random number of turns.

He stays 8 from the left end and 7 from the right, from y 12 to 151, and out of the frames of the goals.

**Who has the keys.** The man for whom the larger of the distance in x and twice the distance in y is the smallest, to where the ball will go. The one who has them counts 8 less, or half when he is nearer than 16. He is all in the colour of his shirt. The team with the ball keeps its man.

**Plans.** Each part of the pitch that the ball is in has a plan: a place for each of the seven men, in one byte. Bits 3 to 7 are x / 32, and the low bits y / 16. Parts 0 to 15 are at A244 and A2B4 for the two teams. The other half uses the row that A22F gives, mirrored, with the teams changed. Plans 0x20 to 0x2F are for kick-offs, corners and kicks from the goal, at A324 and A35C.

## The ball

x has 24 bits, and y, z and the three speeds 16, with 8 bits for parts. Gravity is 13 for each pass, or 7 for a corner and a kick from the goal, until somebody touches the ball.

- On the ground each speed becomes 1/2 + 1/4 + 1/8 of itself in a pass, after 56 passes in which it keeps its speed. **Fault:** the last part is wrong for y, because the high byte is not divided.
- When it comes down, its speed in z becomes half, upwards. Above 0x4E it makes a sound.
- A man takes it when it is lower than 4, from 2 lines above him to 2 below, and up to 5 beside him. Higher up it bounces from his body, below 26, or from his head, below 29. Then nobody in the air can touch it for 8 or 6 passes.
- A kick has the speed at A0D8 for x and A0E8 for y, by his direction. When he runs, it goes up with 0x1C0.

It is out at the sides when y is less than 15 or at least 144. At the ends the limit goes with the goal line: 159 - y. Between 56 and 81, and lower than 30, it is a goal. Between 50 and 87 otherwise it hits the frame. When the ball is out, the whistle blows, and the play goes on when the ball lies still or is 144 away from where it went out.

## Kicks

The taker walks to the ball, the whistle blows, and he kicks with his keys. Each kind has a table of speeds at AB00, 6 bytes for each way: AB00 from the goal, AB36 and AB6C corners, ABA2 throws, ABD8 kick-offs. Another table at AC0E says which way four keys mean.

After a goal all wait for 96 passes, then stand for the kick-off.

## Keepers

A keeper who has the keys stands, and dives with kick: up and to the pitch, down and to the goal, or straight. A dive is nine steps of 6 bytes at A519, A54F and A585: the box, the time, two figures, y, and the way in x. A box at A656 has the limits of the ball's height and y. The ball must be less than 8 from the line 168 - y. Then it goes back with a speed of 0x1C0 in x, and in y with a random part more.

## The computer

- With the ball, he looks for the nearest man of the other team in front. When that one is far away he goes on, and otherwise round him. Now and then he takes a random way, and kicks when a man of his team is there. Near the goal the way comes from the zone at AFE8.
- Without it, he goes to where the ball will be. When somebody has it, he goes beside him first.
- **Fault:** when the ball is at the lower side and he comes from behind, he goes to the place of man 4.
- His keeper dives when the ball comes fast enough and will cross the line, up or down by the line.

The level gives the distance at which he goes for the man with the ball, 32, 36 or 40, and how long he turns away from a ball that he cannot reach, 0, 6 or 16.

Random numbers are the bytes of the ROM from 0500 on, one after the other, and the refresh register for the turns.

## The clock

A minute is a number of interrupts, by the length of a half: 286, 923 or 2833, and 32 more in which its digits roll. A half ends at 45 and 90. When nobody has won after 90, two more with 15 minutes each follow.

## The cup

Eight teams. Players and computers are drawn in turn, so that a player meets a computer when there is one. The program plays the games of two computers by itself. A draw is played again. Who leaves a game loses it. The level goes up for the semi finals and is the highest in the final. When the computer opponent is off, a player wins against each computer without a game.

## Sound

The interrupt plays all sounds on the speaker. A sound is a row of notes, one byte each: the low 5 bits plus 7 are a number in the table at B47B, 0x1F is a rest, and the high bits are the length in interrupts, 2 to 16.

A note is a pattern of 24 bits, again and again. The first two bytes of its entry in the table, plus some 142, are the T-states of one bit. The third says how many times the pattern comes in each interrupt.

| Sound | Notes | Pattern |
|---|---|---|
| the tune at the start | B1E3, 262 notes | B1DD and B1E0 in turn, one for each interrupt |
| the whistle for a kick | B2EC, 12 notes | B2E9 |
| the whistle when the ball is out | B2F1, 7 notes | B2E9 |
| the ball | B2F8, 1 note | B2F9. It does not play when another sound does |
