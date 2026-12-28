# How it works inside

An Arduino sketch without extra libraries. Everything that needs no board (screens, fingers, mouse, sound, recorder) is in plain C++ headers, so `./test.sh` tries it on a computer.

| File in `pendant/` | What |
| --- | --- |
| `pendant.ino` | The tasks: fast lane, sound, card, cable, Bluetooth, screen |
| `board.h` | The chips |
| `face.h`, `paint.h` | Screens and pages, drawing |
| `figure.h`, `../figure/` | The eight figures: play their movements; how they are drawn and packed on a Mac |
| `souls.h` | The characters: eyes, lids, mouth, colours, how lively. A line each |
| `eclipse.h` | Cauta's own sign, the ninth look: a ring of light around a black moon, drawn while it moves |
| `touch.h`, `mouse.h` | When a finger begins and ends; what fingers and hand do as a mouse |
| `days.h` | When the recorder opens |
| `link.h`, `sound.h` | The line: text and sound |
| `letters.swift` → `letters.h` | The letters, drawn once on a Mac |

## The chips

| Part | Address or pins |
| --- | --- |
| Screen CO5300, 466 x 466 | CS 12, clock 38, data 4 to 7, reset 39. The glass begins at column 6 |
| Touch CST9217 | 0x5A, INT 11, reset 40 |
| Bus | SDA 15, SCL 14 |
| Power AXP2101 | 0x34. The program never changes its voltage rails |
| Clock PCF85063 | 0x51 |
| Movement QMI8658 | 0x6B. X points to the top of the glass, Y to its right, Z into the board |
| Speaker ES8311, microphones ES7210 | 0x18, 0x40; MCLK 42, BCLK 9, WS 45, out 8, in 10, amplifier 46 |
| Card | clock 2, command 1, data 3, select 41 |
| Motor, chain and dock, on the header | 18, 17 |
| Free on the header | 16 |

## The fast lane

`feeling()` in `pendant.ino` reads fingers and hand and moves the mouse. It is a task of its own that goes before the picture, because a whole picture takes about a tenth of a second. Its longest wait, measured with `!lane`: 8 ms.

- **Touch.** The chip calls on its line when it has news. Asked in between, it often answers one byte too early; `spots()` reads that as well. `test/touches.txt` are 400 real answers with 181 fresh places. Without this, 96 of them were lost, and every gap looked like a lifted finger and became a click.
- **Two quick taps.** A lift is said once, whole. After that the chip repeats the old place for up to 50 ms, in broken answers. Taken for a finger, they made one long touch of two quick taps. `Fingers::feel` leaves them out (`stale`).
- **Movement.** The chip says up to 15 degrees a second when nothing turns. `Air` learns that at the start, while it lies still, and slowly in a calm hand. Without it, the pointer runs to the side of the screen.
- **The wheel.** A Mac hardly looks at the size of a click, only at how soon the next one comes. Measured: more than 150 ms apart, a click moves a tenth of a line; 100 ms apart about 2 lines; 50 ms apart 14 and more. So `Pad::beat` turns the finger's speed into an even beat instead of counting points. The page follows the finger when “natural scrolling” is on. `!roll 100 320` slides for you.
- `remotes` is the lock around everything that goes to the computer, `line_` the one around the chips' bus.

## Smooth pictures

Measured on the board, pictures a second: at rest 30 (only the ring is sent; more would only cost battery), scrolling an answer 42 to 45, turning the light over 70. The figure 30 while it rests, about 60 while it is shaken; the finger in the menu about 120. A new character stands there half a second after it was picked; until then its large head does. A full picture takes 19 ms to send at 40 MHz.

- Only rows that changed are drawn and sent (`Rows`, `choose` in `paint.h`).
- The big memory is slow, so what moves with the finger is drawn straight for the screen (`LIVE` in `face.h`).
- News waits until the finger is gone, and the ring stands still.
- **The list of places** scrolls with 28 pictures a second on a pendant that hangs a quarter turned (10 before). The glass then takes the picture column by column, so the list is drawn once, laid into the big memory column by column as well, and while the finger moves it each piece is copied straight from there (`rolls()` and `slidesBy()` in `face.h`). Sending alone would allow about 40.
- The figures are not worked out on the board. `python3 figure/pack.py` draws 216 pictures of each one's movements in 3D on a Mac (all eight: some minutes) and packs them into `build/figures.all`, about 13 MB; `flash.sh` writes that to its own part of the flash (`partitions.csv`). The chosen character, up to 4 MB, is unpacked to the big memory by the second core; its resting pictures come first, so it stands there before the rest has arrived. Most pictures hold only what differs from another one, and only the rows and columns that change go to the glass. Leaning and giving way are worked out live, row by row. Between two movements it always passes through its resting pose, or walks from its chair, so nothing jumps.
- Without these pictures there is the face: a ball of glass that is worked out once for each character's colour. Only the rows with eyes, mouth, words and waves are drawn; a lid is the ball's own glass, laid back over the eye.
- Changing the character: the heads stand in a row that goes with the finger (`carousel` in `face.h`). A head is a small portrait drawn in any size; 2.2 times as large it lies exactly on the head of the figure, so the portrait can become the figure without a jump, and the body unfolds when it has been unpacked.
- **The eclipse** (`eclipse.h`, [picture](eclipse.png)) is no film: the board draws it live, by the same rules as Cauta on the Mac. It wakes with one point of light, the ring moves with the voice while you speak, the moon travels while it thinks, and light goes out from it while it answers. In the menu the moon points at the icon under the finger. Soft light is worked out only at the corners of squares of 4 x 4 points and spread between them, metal and edges point by point where they are thin. It is silver by itself, gold while you or Cauta speak, a deeper amber when it needs your yes; nothing begins or ends with a jerk. Its drawing stays in the quick memory (`STAYS_QUICK`).
- **Nothing is seen half done.** The glass reads its picture 60 times a second, a figure or the eclipse often takes longer to draw. So they are finished in the big memory first and go out from there in step with the glass, while the next one is already being drawn (`calm()` in `board.h`). Torn pictures before and after, on the board: 29 of 87 and 0 of 85 while characters roll by, 51 of 74 and 5 of 92 with the eclipse among them, 20 of 117 and 0 of 178 in a moving hand. The eclipse gets about 25 to 28 pictures a second in gold with its light, about 47 while only the hand moves it.
- The big memory and the program's flash share one way: the more goes through the big one, the longer both cores wait for their program. The chip's own copier made it slower, not faster. What helped was the drawing in the quick memory. Room for it came from the ring of light around the old face, 37 KB, which lies in the big memory now. With less than about 6 KB of quick memory left the card does not open any more, and a recorded day ends.
- Every page wears the colour of the character (`tone()`).
- The figure is large at home and small in the middle of the menu, where it looks around and points (18 pictures in a circle, 30 a second). It never comes over a page or a finger by itself, and a talk that was left does not come back over what is open.
- What changed goes out first and only as wide as it is, then the ring, which nobody sees torn. With the face, the ring comes along with every second picture. Before that, every picture of the calm face was seen half written; now none of 122.
- Pictures begin only when writing and reading cannot cross, so none is torn. The chip's own beat on GPIO 13 tells when.

`test/look.cpp` checks that this gives the same picture, point for point, as drawing everything anew. It also lets a finger and news come by chance, 24,000 steps of it, and looks after every one whether the glass shows what it should.

**A trap:** an order to the screen without a value must not carry `SPI_TRANS_USE_TXDATA`. The driver refuses it, and the screen never wakes. `begin()` therefore looks at the beat: 60 a second, none while it sleeps.

## Brightness

The glass runs in the chip's bright mode (`0x66` = 2) with its “sunlight readable enhancement” on high (`0x58` = 6: bit 2 is the switch, 2 is the level). That gives the strong, warm colours. In this mode `0x63` is the brightness, otherwise `0x51`; `light()` sets both. It is the brightness that was chosen, on the battery as well. Six seconds before the dark (on the cable: after ten minutes) it falls to three quarters, in the same mode, because leaving the mode makes the colours dull at once. The button Vivid in the settings switches the mode.

## What rests on the battery

In the dark for three seconds: the two sound chips and their beat. After twenty: the driver of the glass (`0x10`), not only its light. The processor runs at 80 MHz, touch is asked five times a second (a finger calls by itself), Bluetooth calls out once a second instead of five times. A finger brings all of it back with the first picture. While it records, the microphones stay on. How much longer the battery lasts was not measured: the board cannot measure its current.

## The app sleeps, the line stays

A host on a phone cannot run all day. So it may say `pocket 1`: it sleeps now, but holds the Bluetooth line. The pendant then counts as connected and tells how it is only every ten minutes. When a finger comes it says `> wake`, and while it listens, waits or speaks, `> here` every four seconds, so that iOS lets the app run on. `pocket 0` ends that.

**The pendant leaves the speed of the line to the phone.** A slower line would save a little battery. But an iPhone takes up to 10 seconds for each change, two changes collide, and meanwhile the line stands still; if the pendant skips meetings (latency), this radio sends and hears only once or twice a second. First words and whole answers were lost that way. Words and sound wait in one row of six seconds, so that none is lost or overtakes the other.

A computer that was paired is never forgotten before another one is really there. If it does not come within twenty seconds after it was called, its owner may pair it anew, and has to remove the pendant from the computer's list first: only one side had lost the key.

The phone with Cauta's app and the computer are connected at the same time. The Bluetooth library has room for only 8 subscriptions of all devices together; an iPhone takes 6, a Mac wants more than the 2 that are left. By itself the library then throws out the other device with its key, so whoever was paired last had pushed out the first. `makesRoom` decides instead: it lets go of what a stranger or a phone wanted of the mouse, then of what the phone's app asks anew at every connection, and never of a device. `!room` overfills the list on purpose and tells what stayed. The phone's address is also kept, so that it is never taken for the computer that is being looked for.

## The iPhone's music

iOS lets every paired device lead its player: Apple Media Service. `apple.h` looks for that service as soon as the paired iPhone is there, asks to be told about title, artist, state and volume, and writes one byte for each button. So the phone called the pendant, and still answers its questions. If it has no such service, or refuses, the buttons send `music …` to the host as before.

## Who calls, and who writes

An iPhone tells every paired accessory about its notifications, if its owner allows it (Apple Notification Center Service). `apple.h` asks for it after the music, `notices.h` takes the packets apart and is tested on the Mac. Only calls and new messages of people count: nothing silent, nothing that was there before, no groups. Calls can be answered and declined. **Apple lets no accessory reply to a message**, so replies go through the host.

The card says who has written, never what: others see the glass too. It comes only on Home. Over a page in use there is just a short buzz, and while its owner sleeps nothing.

## Memory

The quick memory is small. With the mouse and the card there are about 27 KB left (`!glass`). Three helpers keep their notes in the big memory; only tasks that never write to the flash may do that. Below about 10 KB the card no longer starts.

## Recording

`Gate` in `days.h` opens for a sound that hums like a voice, or for one ten times louder than the room, and keeps the half second before it. Fans, rain and most traffic stay out; a whisper may, too. “Save a moment” keeps everything. An hour of speech without a pause is about 30 MB.

## Being worn

`tilt()` in `face.h`: hanging, the top points up and the glass forward, and only the face shows. Lifted within 5 seconds, or tilted 30 degrees beyond flat, the picture stands on its head, which is upright for the one who looks down on it. Lying on a desk changes nothing.

**Photos and maps.** The host makes them ready, 11 to 18 kB as JPEG, already fading into black where words stand. The decoder in the chip's own ROM unpacks them in 0.13 to 0.25 seconds, on the core that does not draw, into one of the three page sheets that nobody needs while Maps is open (`maps.h`, `unpack()` in `face.h`). So a full-size photo costs no more memory than the packed bytes. Room is kept outside for three of them, one map and eight small ones for the list, about 225 kB with the small ones unpacked (calculated). A small photo of 88 x 88 points weighs 2 to 3 kB, so a whole list of eight is lighter than two large ones; until the large one of a card is there, its small one stands in its place, blurred. Any page that wants its sheet back stops the unpacking first. Over an iPhone a photo takes about a second, if the app sends pictures without waiting for an answer to each packet.

**A map for the finger.** The host draws it from OpenStreetMap's vector tiles, as large as is asked for: from one corner of a street to a whole region. It has 656 x 656 points, 95 more than the glass on each side, and lies unpacked across two of the page sheets, so while a finger moves it nothing is drawn, only copied: 25 to 28 pictures a second, as many as the wire to the glass carries (measured). Unpacking it takes 0.33 to 0.46 seconds. It travels in half its size, which costs a third of the bytes and hardly shows. When the finger rests near an edge, or nearer and further were tapped, the pendant shows what it has at once, enlarged if need be, and asks for a new map around that place; the line `chart` says how the new one lies on the old one, so nothing jumps, even if the finger went on meanwhile. Two fingers make it larger or smaller around the place between them; the board shows that at once from the map it has, and asks for exactly that size when they are lifted. The first map stays in the memory, packed, so the way back to it needs no radio: it is only unpacked again.

A map under the finger is only copied, so what limits it is the wire to the glass: 18 ms for all points, and 0.05 ms for each order. `bands()` in `paint.h` cuts it into whole rows, and an order that would say the same as the last one is left out; the driver's part between two orders lies in the quick memory (`library/settings.py`, 7 kB). Measured on the board: 29 pictures a second with one finger or two, before that 20. The names are written on it once by the board, in its own letters.

**Directions.** The same map, turned so that the way ahead points up. The arrow is not in the picture: each `going` line says where it stands on the newest map and on the one before, and the board draws it on top. The map runs along under it. So a step costs one short line, and a new map is needed only when its edge comes near or the way bends. Until it is unpacked, the one before stays, with the arrow in its right place there. Without a place from the phone the map stays, with a grey arrow at the start or where they were last, and the page says what can be done about it. The steps come only when its words are tapped.

**Which side is up.** From the start the USB port is up, as in the newest case. A case may hold the board with another side up. Hung still for five seconds that way, `hang()` in `face.h` turns the picture a quarter, and it is remembered (`!top` shows it, `!top fixed` keeps it as it is, `!top auto` lets it turn again). The known drivers of the screen's chip have no order that swaps rows and columns, so each piece of the glass is painted as a narrow, tall piece of the picture and turned on its way out (`tiles()`, `turned()` and `turn()` in `paint.h`). The pieces still go out from the top of the glass to its bottom, so nothing tears. Finger and mouse turn with it.

On a cable the glass stays bright for 2 minutes and half bright until 15. On the battery it is dark after 1 minute (15 seconds to 5 minutes in the settings), and recording goes on.

## Battery

It charges with at most 400 mA to 4.2 V, so 1100 mAh take about 3 to 3½ hours from empty (calculated). On the battery it writes down now and then how it is, and tells the host when the cable is back (`> run …`). `ended=ff`: it ran until the cable came. `ended=81,…`: it had lost its power.

The power chip's own gauge is not used: it said 61 % while the charger was already in its last phase. `gauge.h` goes by the voltage, slowly, and never up without a cable. How far that is off with this battery is not measured. `!life` tells what a day cost.

**It sleeps between two moments.** In the dark, without a cable and with nothing to record or say, the whole chip sleeps for some milliseconds at a time (`nap.h`). The radio wakes it for each meeting with the phone; finger and button wake it too. The ready-made libraries of the Arduino boards come without that, so [`library/`](../library/) builds Espressif's own ones with it switched on. Without them everything works as before, only the battery empties sooner.

Measured with an iPhone and a Mac connected: it sleeps 71 % of the time in the dark. The board cannot measure its own current. Espressif gives 3.3 mA for this kind of sleep against 17.9 mA with the radio's sleep only; what that means for a day shows `!life`: one night in the dark, with nothing recorded, took it from 98 to 76 % in 6¾ hours, so about 3.3 % an hour. That would be about 30 hours from full to empty (calculated, and the percent themselves are read from the voltage). A recorded day is not measured yet. While the picture is on it does not nap; then only the radio rests between its meetings.

**While it records in the dark** it cannot sleep, the microphones never pause. But it does as little as it can: the sound takes its beat from the crystal, so the chip may fall to 40 MHz (with one changed line in Espressif's sound driver, see `library/build.sh`); the loudspeaker's chip sleeps until something plays; the card gets a second at once instead of 50 small pieces; the screen's 60 beats a second wake nobody; and whether a sound hums like a voice is only counted when there is a sound. Measured with a computer's voice and the microphones asleep: 51 to 58 % of the time at 40 MHz (before: never), and the recording is the same as the original without a hole. The red point stays on, so the screen does too. The current was not measured.

**What shows that it records:** a white point at the top of every page, also in the dark; on Home it stands beside how long it has recorded, above the clock. Yellow: a moment is being kept.

**While its owner sleeps, the recorded day pauses** (`slumber.h`). On the battery, when for half an hour nobody spoke and nothing moved it, the microphones close, the white point goes and the chip sleeps as in any dark night: 66 % of the time in a test of 13 seconds. A touch, the key, the cable, or being moved for some seconds goes on with the same day; hanging upright on somebody a small movement is enough; turning over in bed is not. A voice alone cannot wake it, because nothing listens then. With the cable in it never pauses. `!slumber` shortens the half hour to 4 seconds for a test.

**Traps.** This board has no second crystal for the radio's clock, so the main one stays on in sleep (`BT_CTRL_MAIN_XTAL_PU_DURING_LIGHT_SLEEP`), else the radio never lets the chip sleep. A line that wakes it and stays low would keep it awake for ever: such a line stops waking it and is only looked at 5 times a second. The cable's port is dead while it naps, so it does not nap with a cable (`!nap` does, for a test, and joins the port again afterwards). A Mac meets a mouse every 7.5 to 30 ms and refuses the usual wish for less (0x23); asked by L2CAP it agrees to 150 ms in the dark, 45 ms awake and 15 ms while the pointer is used. It sometimes agrees and does nothing, so the pendant looks and asks again. The iPhone is never asked for anything.

## When it answers

It speaks unless the volume is 0. Before the figure's feet stands a board with the words that are heard at this moment: the host sends `saying …` when a sentence begins to sound; without it the board follows the answer at the speed of talking. A tap on the board shows the whole answer. If no sound came for 12 seconds, that happens by itself.
