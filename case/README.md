# The case

For the Waveshare ESP32-S3-Touch-AMOLED-1.75. Every shape is made by Python with numpy, with its checks for walls and collisions, so other sizes are a number away.

Nine designs: **version 9**, the newest, is the slim river stone, one case for neck and arm (35, 36), **version 1** is round (2, 3, 5, 11, 12 below), **version 2** is the pebble (13, 14, 15) and the river stone (17, 18), **version 3** is the stone that locks on its chain (19 to 22), **version 4** is the smallest one, without a cap (23, 24), **version 5** the slimmest, without loudspeaker and magnets (26), **version 6** has the battery below the screen (27), **version 7** is the drop (28), **version 8** the smooth drop (29), and the same for neck, desk and arm (32). What each taught: [How it came about](../docs/versions.md).

## Which one

| You want | Print | Thick | Time, plastic |
| --- | --- | --- | --- |
| **The slim river stone** (`river.py`), 55 x 62 mm, no loudspeaker. Print this first: its front and four keys | `print/35-river-front.3mf` | | 1 h 28, 11 g with support |
| Its back, for the neck and the arm: a band of 38 mm goes through its own edges | `print/36-river-back.3mf` | 20 mm | 2 h 10, 16 g with support |
| Later, instead of 36: the same with a window for the pulse sensor in a soft bump | `print/37-river-back-with-sensor.3mf` | 20 mm, 23 at the bump | 2 h 11, 17 g with support |
| **The smooth drop** (`smooth.py`), 53 x 83 mm: the drop, stronger and smooth on both faces, keys that reach. **Better print 32:** here Bambu Studio warns that the tongue and the keys' caps begin in the air | `print/29-smooth-drop.3mf` | 20 mm | 4 h, 33 g with support |
| **One case for neck, desk and arm** (`arm.py`): the smooth drop with a hidden tunnel for a strap of 20 mm and a place for a pulse sensor. Complete, instead of 29 | `print/32-final.3mf` | 24 mm | 4 h 52, 43 g with support |
| **Print this first: the lock of 32 alone** | `print/33-lock-test-first.3mf` | | 1 h 45, 15 g |
| **New buttons for 29 and 32** (`smooth.py keys`): in 29 and 32 all four are made for the right side, so the left one does not reach. Here each pair has a left and a right one. Not tried yet | `print/34-corrected-buttons.3mf` | | 21 min, 2 g |
| The drop (`drop.py`), 53 x 83 mm. **Better print 32:** this one's hooks and key posts broke: round all over, USB port above, loudspeaker, an upright battery of 8 x 29 x 41 mm, no magnets | `print/28-drop.3mf` | 20 mm | 132 min, 23 g |
| **Battery below the screen** (`chin.py`), 54 x 89 mm: with loudspeaker and the 1100 mAh battery, no magnets | `print/27-battery-below.3mf` | 20 mm | 163 min, 31 g |
| **The slimmest** (`thin.py`), 54 x 61 mm: no loudspeaker, a thin battery, no magnets | `print/26-slimmest.3mf` | 19.5 mm | 99 min, 17 g |
| **The smallest, with the loudspeaker** (`small.py`), 56 x 73 mm | `print/23-small-with-speaker.3mf` | 24.6 mm | 149 min, 26 g |
| **The smallest, without it**, 57 x 66 mm | `print/24-small-without-speaker.3mf` | 23.8 mm | 129 min, 23 g |
| **Print this first: the lock alone**, the pendant's top with cap and hook | `print/19-lock-first.3mf` | | 39 min, 9 g |
| **The stone that locks** (`lock.py`), layers 0.12 | `print/20-stone-with-lock.3mf` | 24.6 mm | 175 min, 31 g |
| **The same without a loudspeaker**, 8 mm shorter, for a voice in your earphones | `print/21-stone-without-loudspeaker.3mf` | 24.6 mm | 158 min, 29 g |
| Its stand for the dock, for both. The box is `dock_base.stl` as before | `print/22-lock-dock.3mf` | | 63 min, 23 g |
| **A key sinks in and stays there? New keys and strips** for a river stone that is printed already (17, 18) | `print/25-new-keys-for-the-stone.3mf` | | 18 min, 2.5 g |
| **Before the pebble: your magnets and loudspeaker** | `print/13-magnet-and-speaker-test-first.3mf` | | 15 min, 3 g |
| **The pebble: battery, loudspeaker, keys, magnets** | `print/14-pebble.3mf` | 24.6 mm | 105 min, 30 g |
| **Print this first: four lengths of the keys, and the pebble's lower end** | `print/16-keys-and-click-first.3mf` | | 39 min, 7 g |
| The river stone, the same inside in another outside (`stone.py`, `stone.png`). Print 16 first | `print/17-river-stone.3mf` | 24.6 mm | 120 min, 36 g |
| The same stone with a finer surface: layers 0.12, slow outer walls, a seam that fades out. For matte PLA | `print/18-river-stone-fine.3mf` | 24.6 mm | 179 min, 34 g |
| **Its dock** (the box below is the old one: if you have it, print `pebble_stand.stl` alone) | `print/15-pebble-dock.3mf` | | 94 min, 37 g |
| **To try the board in your hand** | `print/1-ring-first.3mf` | | 20 min, 4 g |
| **To wear it without a battery** | `print/3-wear-now.3mf` | 16.6 mm | 32 min, 9 g |
| **To wear it with 1100 mAh** | `print/5-with-battery.3mf` | 23.8 mm | 49 min, 15 g |
| **To try your magnetic connector** | `print/10-pin-test-first.3mf` | | 14 min, 2 g |
| **To find the slot that grips it** (four, each tighter) | `print/10b-pin-test-four-sizes.3mf` | | 19 min, 4 g |
| **To dock it and take it off the chain** | `print/11-pendant-with-pins.3mf` | 23.8 mm | 61 min, 19 g |
| **The dock for the desk** | `print/12-desk-dock.3mf` | | 90 min, 34 g |
| The necklace that comes off its holder | `print/2-all-four-parts.3mf` | 23.6 mm | 52 min, 16 g |

The projects are for Bambu Studio (Bambu Lab A1, 0.4 nozzle, PLA, layers 0.16, no supports). Times are its own estimates. For other printers take the `.stl` files; each lies the way it is printed. For daily wear PETG is better.

**Printed so far:** the first ring; the board fits. Both pin tests; the slot with two dots holds the connector. The test of magnets and loudspeaker: three dots hold the magnets, the loudspeaker was a little loose and has less room now. The pegs of the holder and the dock and the back's latches broke in use; the pebble has neither. The drop (28): its back's two thin hooks and the posts of its keys broke while it was put together, no pair of its keys reached the board, and its front was as rough as the plate it lay on. All others are checked by the program only.

## Keys that stick

In the first stones nothing stopped a key on its way in: it could sink until it met the board, and hold the board's button down. The pendant then went on listening. Now the strip behind each key has a second prong, which stands in a notch of the key: it goes in 0.65 mm and no further. The fronts did not change, so **new keys and strips are enough** (`25`). Do not mix them with the old ones: the new strip does not go past an old key.

![The new key with its strip, and the key with a spring for the smallest pendant](keys.png)

The smallest pendant (`blades.py`) has keys of one piece with a thin blade that springs back by itself, and walls that stop it both ways. All of this was checked by the program; nobody has pressed them yet.

## First: which board do you have?

Waveshare gives two depths for the same board: from the front of the glass to the back of the circuit board **6.90 mm** on the [shop page](https://www.waveshare.com/esp32-s3-touch-amoled-1.75.htm), **7.65 mm** in the [drawing and 3D model of August 2026](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-1.75/Resources-And-Documents). Measure from the front of the glass to the end of the three brass posts: **10.4 or 11.15 mm**. `chin` (27) takes both, `drop` (28) is made for 7.65: the author measured 11.15 on the board that is worn here. All other cases are made for 6.90; with the deeper board the slimmest one does not close (its tray stands 0.35 mm too high), and the keys' tips may meet the board's edge instead of the button.

## The slim river stone (`river`)

![On the neck, from the side, its back, the band through the edges, on the arm, with the sensor](river.png)

One case for the neck and the arm: 35 and 36. For the arm, push the band into the slit at one side of the back, across the back, and out through the slit at the other side. No screw is opened and nothing is added. The battery (EEMB LP903042, 1100 mAh) stands behind the board, down between the sockets and the brass posts; its author measured 17.2 to 17.4 mm from the glass to its back. There is no loudspeaker and no place for the vibration motor. **Nobody has printed it yet.**

- **To buy or find:** countersunk screws, two **M2 x 10** for the holes beside the battery and one **M2 x 6** for the hole in the left slit (seen from behind), into the board's brass posts. **Never the long one in the left hole:** it would reach the board. Two bits of filament, 6 mm long, keep front and back in line.
- **After printing:** push the support out of both slits with a thin tool before the back goes on.
- **Keys:** plain sliders at the two lower corners. One pair has no dot, the other, with a finger 0.8 mm longer, has one. Begin without a dot; if a press does not reach, take the other.
- **Order:** board into the front, keys, a thin sheet of plastic over the board's parts, battery with its plug, back, screws. The screws only close the case: they must never press on the battery. If the back does not close by itself, stop.
- **Band:** the slits are 36.4 mm high and 2.6 mm wide, 0.9 less at their ends, for a soft elastic band of 38 mm. The edges that hold it are 5 to 7 mm wide and up to 3 mm thick; calculated, not tried: 5 kg of pull in the middle of one edge comes close to what PLA bears, wearing it is far less.
- **Pulse sensor:** MAX30102, its board up to 18.6 x 13.6 mm, pins cut off, chip in the window of 37. The bump is as high as the band is thick, or the sensor would not touch the skin.
- `python3 river.py fits` checks every part of the board, the battery, the keys pressed and not, the chain and the screws. A battery of its maker's largest size (30.5 x 44) is 0.1 mm too tight; the author's is 29 x 41.

## The smooth drop (`smooth`)

![From all sides, how it goes together, and how its back is printed](smooth.png)

What failed in the drop (28), and what is here instead:

| Failed | Now |
| --- | --- |
| Two hooks of 0.75 mm held the back | One stiff tongue, 24 mm wide, 1.35 mm thick. It is tilted in and never bends |
| The keys hung on posts of 1.2 mm | They hang on a rib of the wall, 3 mm thick, like a door |
| No pair of keys reached | They swing. The finger reaches 21.2 to 23.0 mm from the middle, with one dot 20.5 to 22.4; the board's button ends at about 21.5 to 22.4 |
| The front lay on the rough plate, the words were hard to read | Both are printed **standing**: no visible face touches the plate. The words are larger and 0.65 mm deep |

It is printed in matte PLA with layers of 0.12. Leave the parts standing as they are. Afterwards break off by hand: the support in the round window and in the key windows, and behind the back the two fins with their step.

1. The memory card, then the board from behind, glass first, USB port to the hole above.
2. The **keys** from behind: the cap into its window, the round hook onto its rib. First the pair without a dot; if it does not click, the pair with one dot.
3. The **holder** (the old one from 28 fits) onto the brass posts, the loudspeaker into it, the battery below.
4. The back: **its tongue below first, held at an angle**, then press it shut above. Then the chain through both: now it is locked.

The program checked it. Nobody has printed it yet.

## Neck, desk and upper arm in one (`arm`)

**How it goes together, in nine steps** (seen from behind, USB port above: `BAT` is the upper socket, `SPK` the lower one):

![The parts in a row, then each step](assembly.png)

![From the front, the side and behind; on the arm; the two pins; the sensor's place](arm.png)

The smooth drop with a back that is 3.9 mm deeper, 24 mm in all. A tunnel for a strap of 20 mm runs through its middle, and below it a small one for a second strap of 10 mm. **From the front nothing of them is seen.** It is a complete case with a front of its own; the holder, the keys and everything inside are those of 29.

- **On the neck or the desk:** as before, the chain goes through and locks it.
- **On the arm:** take the chain out and push the two pins into its holes until they click. A fingernail below the head pulls them out again. Their heads follow the round case and stand out 0.9 mm; a left one does not fit on the right. Two pairs are in the print.
- **Strap:** one of up to 20 mm, up to 2.5 mm thick; 650 mm are enough for every arm. If it does not stick to itself, a slider holds it. For running, a second strip of 10 mm through the small tunnel: the battery makes the lower end heavy. By a rough estimate (80 g, shaken with 5 g, the strap pulled with half a kilogram) the wide strap alone holds four times what is needed against tipping.

**How strong the lock is** (`strength.py`: each part cut into small cubes and loaded, with the maker's numbers for matte PLA, along and across the layers):

| Part | Would break at about |
| --- | --- |
| The pin, each side | 11 kg |
| The front above the pin, each side | 13 kg |
| The back below the pin, each side | 13 kg |
| The tongue below | 17 kg |
| The front's ledge for the tongue | 26 kg |

It is a calculation with perfect layers and a steady pull; a blow, sweat and age are not in it. The straps pull on the back alone, so the lock only carries the front with what is in it. **Print 33 first**: the lock alone, top and lower end, to try it by hand. Then try the whole over a bed.

While it is printed, seven small ties carry the tongue. Break the step below it off together with the fins, and cut away what is left of the ties.

**A pulse sensor** (MAX30102, 18 x 13 mm, up to 18.4 x 14.4) fits above the strap: from inside, its pins cut off flush, held with thin double-sided tape. It looks through the window and lies 0.5 mm below the skin side. Its wires pass behind the loudspeaker to the header. Without a sensor `arm_blank` closes the window. On its board a solder pad chooses 1V8 or 3V3 for the two data lines: this board needs **3V3**. Its address, 0x57, is free here. The pendant's program does not read it yet.

The program checked the case. Nobody has printed or worn it yet.

## The drop (`drop`)

![Beside the river stone, from the side, and what goes where](drop.png)

53 x 83 x 20 mm, 17 g of plastic when worn; the river stone is 64 x 78 x 24.6 mm. The board stands with its **USB port above**, so the loudspeaker lies between its sockets and posts and the battery stands upright below it. That makes the lower half narrow, and because nothing lies in front of the battery there, it is round like a pebble. The picture turns with it: hung up like this for five seconds, the pendant notices by itself which side is up, and remembers it.

**You need** a board with 11.15 mm from the glass to the end of its brass posts (see above), a battery of at most **8 x 29 x 41 mm** with its circuit, and the loudspeaker (30.3 x 20.3 x 7 mm). No magnets.

On the front is Cauta's eclipse, on the back "Cauta Labs", "Founder" and the name of its author. `LOGO` and `LINES` in `drop.py` change them.

1. The memory card goes in first: its slot is inside. The board from behind, glass first, USB port to the hole above.
2. The two **keys**: the short arm points to the board's button, the thick end goes onto the small bar in the wall. Four pairs, one to four dots: take the first one that clicks and does not click by itself.
3. The **holder** onto the three brass posts, then the loudspeaker into it, open side to you, its plug into SPK.
4. The battery below, wires down; its upper edge lies on the holder. The wire goes up on the left, over the key, to BAT. Spare wire and a round motor of 10 x 3 mm have room under the battery. Nothing may press on it.
5. The back: its hooks below first, then press above until it clicks. Then the chain through both. While it is on the chain, the back cannot come off. To open: chain out, a fingernail into the slot above the USB port.

It was printed once, and broke: see the smooth drop above.

## Battery below the screen (`chin`)

![Beside the river stone, from the side, and what goes where](chin.png)

54 x 89 x 20 mm, about 25 g of plastic when worn; the river stone is 64 x 78 x 24.6 mm. The loudspeaker lies on the board, between its sockets and its brass posts, and looks to the back; its sound leaves through slots at both sides. The battery sits below the screen, its upper edge just behind the board. As in the slimmest one, the chain keeps the back shut.

**You need** the 1100 mAh battery (44 x 30.5 x 9.4 mm) and the loudspeaker (30.3 x 20.3 x 7 mm). No magnets.

1. The board from behind, glass first. Then each key into its slot from behind, thin tip first. Four lengths, one to four lines: take the first one that clicks and does not click by itself.
2. The **holder** onto the three brass posts. There are two: one line for the board of 6.90 mm, two lines for 7.65. The right one touches the posts and ends 0.1 mm below the edge of the case. If the back does not close, it is the wrong one; if the board can move back and forth, too.
3. The loudspeaker into the holder, its open side to you, its plug into SPK.
4. The battery below, its wires at the side of the USB port: there a channel leads up to BAT. It needs about 60 mm of wire. A pair of plugs and spare wire have room under the battery, beside the ribs. A round motor of 10 x 3 mm fits into the ring under it. Nothing may press on the battery.
5. The back: two hooks below first, then the tab above. Then the chain through both.

The program checked it with both boards. Nobody has printed it yet, and nobody has heard how the loudspeaker sounds through the side slots.

## The slimmest (`thin`)

![Beside the river stone, from the side, and how the chain keeps it shut](thin.png)

54 x 61 x 19.5 mm. Three things made the others thick and wide: the battery of 9.4 mm, the loudspeaker, and the magnets with the walls around them. Here the battery is a thin one, the voice comes from the earphones of the iPhone, and **the chain itself is the lock**: the back hangs on two hooks below, and above it has a tab with a hole. The chain goes through front and tab. While it is on the chain, the back cannot come off.

**You need** one lithium cell **503040** (5 x 30 x 40 mm, about 500 to 600 mAh) with its own protection and a two-pin MX1.25 plug, no longer than 42 mm with its circuit. **Compare plus and minus with the board before you plug it in**: sellers wire that plug both ways. No magnets, no connector, no loudspeaker.

1. The board from behind, glass first. Then each key into its slot from behind: the thin tip first, until its foot is level. Four lengths, one to four lines: take the first one that clicks and does not click by itself.
2. The tray, the motor in its hole, the battery with its plug in BAT. Do not squeeze it.
3. The back: its two hooks below first, then press the tab into its place above until it clicks.
4. The chain through the hole. Done. To open it: chain out, two fingernails into the pockets beside the tab.

It charges through its USB-C port. The program checked it; nobody has printed it yet, and the 503040 was not measured, its size comes from its name.

## The smallest (`small`)

![The stone before and the two small ones at the same scale, and three ways to colour them](small.png)

No cap, no connector, no magnets above: the chain goes straight through the pendant. So nothing can come off, and it is lighter: 23 g of plastic when worn, 20 without the loudspeaker; the stone had 32. It is taken off by the chain's clasp and charged through its USB-C port; it does not fit any of the docks here.

**You need** four round magnets of 6 mm for the back. Inside, everything is put together as in the pebble, from step 3, but its keys go in **after** the board: each slides into its slot from behind, foot last, and needs no strip. There are four lengths (one to four lines); take the first one that clicks and does not click by itself. The tray is its own: do not mix it with older ones.

**It looks smaller still in black**, because glass and case become one. Or print the front in two colours: put it on a plate of its own and add a filament change at 9 mm; print the back and the keys in the second colour.

The program checked it. Nobody has printed it yet.

## The stone that locks (`lock`)

![Both versions, the hook, and the lock in three steps](lock.png)

The stone before it fell off its chain: two magnets were all that held it. Now the chain runs through a **hook**, and the hook reaches behind a lip inside the pendant. The pendant's own weight keeps it there. 58 x 78 x 24.6 mm with the loudspeaker, 58 x 70 without; the stone before was 64 x 78.

1. **Print 19 first**, 39 minutes, and try it on your chain with two magnets in the top and two in the cap. Which side of a magnet looks where: as in the pebble below.
2. The hook goes into the cap from its flat side, its toe towards the top. Then thread the chain through both; from now on the hook cannot come out.
3. **To put it on:** hold the pendant 2 mm high against the cap, let the magnets pull it in, let it down. It clicks.
4. **To take it off:** hold the cap, pull the pendant lightly away from it, push it up.

The hook is printed on its side and solid (the print files say so), because layers hold least where they are pulled apart. The program checked that it goes in, that it slides, and that it cannot be pulled off, dragged down or pushed up without pulling. By calculation the hook bears about 200 N; **nobody has printed it or pulled at it yet.** Everything inside is put together as in the pebble. The connector's second half is no longer needed in the cap, only in the dock.

## The pebble (`pebble`)

![Worn, from behind, open, in the dock, and its inside](pebble.png)

A soft stone, 55.8 x 73.4 x 24.6 mm. On its back stands who made it (`UNDER` in `stone.py`: write your own; delete `letters_1.npz` and `letters_2.npz` then, they keep the drawn words). The loudspeaker stands in its flat foot and sounds to the ground, through seven slots; a flat channel keeps a table from closing them. No latch and no peg: the back hangs on two stiff hooks above and is held by magnets below, the cap on the chain by two more.

**You need** ten round magnets of 6 mm, up to 3 mm long: pendant 2 + 2, back 2, cap 2, dock 2. The loudspeaker is 30.3 x 20.3 x 7 mm (`SPEAKER`).

**Print the small test piece first.** The holes have one to four dots: 5.9, 6.0, 6.1 and 6.2 mm; the pebble has 6.1. For its owner three dots, 6.1, hold best. The loudspeaker should go through its window with light pressure. If not, change `MAG_R` or `SNUG` in `pebble.py` and run it again.

1. **Magnets first, and mind their sides.** Put them all in one row, so that they hold each other, and mark the upper face of each with a pen. In the pendant every mark looks out, in back, cap and dock every mark looks in. A drop of glue, level with the plastic, then let it dry with the parts away from each other. Thinner ones: something flat below.
2. The connector's half into the top, its wires through the slot to the inside.
3. Both keys from inside into their holes, the one with the dot above. There are four lengths, with one to four lines on them: begin with one line. Push them out as far as they go, or the glass does not pass.
4. The board from behind, glass first. Then push the keys in and feel their click. No click: take the next length. Then a small strip with two prongs goes into the slot behind each key: the long one behind its shoulder, the short one into its notch. If the key is pressed all the way and does not come back by itself, it is too long.
5. The loudspeaker into the foot, its open side to the slots. A strip of thin foam behind it stops rattling. Its wire goes past the battery's end to SPK.
6. The tray with its walls to you, the motor in its hole, then the battery. **Check plus and minus.** Do not squeeze it.
7. The back: hooks first, then let it fall shut. To open it: a fingernail in the notch of the foot.

**In the dock** its own USB-C port stays free: a plug up to 13 x 7.8 mm fits while it stands there. So the dock is useful without any soldering. If the dock's pins are wired, use one of the two, never both.

Keep magnets away from cards with a magnetic strip, and do not wear it with a pacemaker.

## With the battery (`wear_battery`)

1. **Check plus and minus** with a meter against the marks beside the BAT socket. The socket is MX1.25; many batteries have a larger JST-PH plug and need a converter. Use only a cell with a protection circuit.
2. Board into the front from behind, glass first.
3. Battery on the tray, sideways between the tall sockets. Do not squeeze it: it swells a little with age.
4. Click the tray in, then the back.

The battery it is made for: 30.5 x 44 x 9.4 mm. Change `BAT` in `necklace.py` for another one and run `python3 wear_battery.py`.

## With a dock (`dock`)

![On its dock, from behind, and with the chain's holder](dock.png)

**The slot is tried:** exactly as large as the connector (`FIT = 0`, two dots on `10b`). With 0.1 mm around it, it was loose. `10b` helps you find the size for your printer. The dock's slot is printed at a slant, so it may come out a little tighter; then take a fine file to it.

**Print the small test block first.** The connector is 30.5 x 4.41 mm; its depth of 5.5 mm is a guess. One half should go in with light pressure and end level with the top. If not, change `CONN` in `dock.py` and run it again. Measure your cable, too (`CABLE`: 4 mm thick is a guess).

![What to solder](wiring.png)

1. Glue one half into the pendant's front, the flat contacts here. Its wires go through the slot to the inside.
2. The rest goes together like `wear_battery`. A round motor of 10 x 3 mm fits the hole of the tray, with tape on both sides; its small board goes beside the battery, below, if it is no larger than 7 x 24 x 9 mm.
3. Another half goes into the dock, its two wires go down through the foot. Two of the four round pegs are glued in beside it, 4.6 mm long outside.
4. Cut a cable with a **USB-A** plug (from a USB-C plug no current may come). Push it through the hole in the box, wind it past the three posts, then solder. Coins beside it keep the dock on the desk when you lift the pendant.
5. The holder for the chain takes a third half. Only its contacts 1, 2 and 3 are joined.

A side of the dock covers the pendant's own USB-C port on purpose: two chargers at once could damage it. The loudspeaker has its place in the pebble only.

**For later:** two small marks inside the wall, top left and top right behind the connector, show where to drill 2 mm for a thin wire to the ear or the jaw.

## The necklace (`necklace`)

A thin holder stays on the chain, hidden behind the pendant's top. Two pegs carry the weight, magnetic pins only stop it from sliding forward, so it lets go when something catches it. [`necklace_3d.html`](necklace_3d.html) shows it to turn and to open: download it and open it in a browser.

A thin wire may follow the chain to a bone pad behind one ear (`ear_pod`, `nape_clip`). That part is a drawing, not a proven design. Do not wear it while it charges, and keep the battery's wires away from the chain.

## Other parts

| File | What |
| --- | --- |
| `wear_now_holder`, `print/4-…`, `print/6-…` | The small holder alone, with thicker pegs or with pockets for magnetic pins |
| `test_box`, `print/7-…` | A box for the desk: board, battery, amplifier and an ESP32 DevKit |
| `neck_piece`, `print/8-…` | A small Bluetooth board and an amplifier for the back of the neck |
| `sticker`, `print/9-…` | A cup that holds a bone transducer on the skin, to try |
| `button_caps` | Soft caps for the two keys |

## Making the shapes again

```bash
pip install numpy
python3 wear_battery.py
python3 dock.py
python3 pebble.py
```

`make.py` holds the board's sizes and the tools; `neckband.py` and `necklace.py` hold numbers that the others use. The pictures need macOS.

The board's sizes come from [Waveshare's drawing](https://www.waveshare.com/product/esp32-s3-touch-amoled-1.75.htm). The heights of its sockets, keys and USB port were read from the picture, with an error of about 0.3 mm.
