# How it came about

Two cases and three looks so far. All their files are here, so either can be printed and changed. On GitHub a click on a `.stl` file shows it in 3D, to turn with the mouse.

## The case

### Version 1: round

![The first design: worn, its sides, and what is inside](../case/necklace.png)

A round ring for the board, a flat back, and a small holder that stays on the chain. Two pegs carry the pendant, magnets keep it from sliding off. Later it got a magnetic connector with 8 contacts at its top, a holder for the chain with the same connector, and a dock for the desk.

![Version 1 on its dock, from behind, and with the chain's holder](../case/dock.png)

| Part | Ready project | Shapes |
| --- | --- | --- |
| First ring, to try the board | [1](../case/print/1-ring-first.3mf) | [ring](../case/necklace_shell.stl) |
| The necklace | [2](../case/print/2-all-four-parts.3mf) | [shell](../case/necklace_shell.stl), [plate](../case/necklace_plate.stl), [back](../case/necklace_back.stl), [holder](../case/necklace_holder.stl) |
| Without a battery | [3](../case/print/3-wear-now.3mf) | [front](../case/wear_now_front.stl), [back](../case/wear_now_back.stl); the [holder](../case/wear_now_holder.stl) is [project 4](../case/print/4-holder-for-the-first-ring.3mf) |
| With 1100 mAh | [5](../case/print/5-with-battery.3mf) | [front](../case/wear_battery_front.stl), [tray](../case/wear_battery_tray.stl), [back](../case/wear_battery_back.stl) |
| With the magnetic connector | [11](../case/print/11-pendant-with-pins.3mf) | [front](../case/pogo_front.stl), [tray](../case/pogo_tray.stl), [back](../case/wear_battery_back.stl), [holder](../case/pogo_holder.stl) |
| Its dock | [12](../case/print/12-desk-dock.3mf) | [stand](../case/dock_stand.stl), [base](../case/dock_base.stl), [pegs](../case/dock_pegs.stl) |

**What it taught:** the board fits, and so does the connector once its slot is exactly as large as the connector. But the pegs and the latches of the back broke in use, there was no place for the loudspeaker, and round with a ring it looked like a watch on a chain.

### Version 2: the pebble

![The second design: worn, from behind, the cap coming off, in its dock, and inside](../case/pebble.png)

A soft stone. No latch and no peg: the back hangs on two hooks and is held by magnets, the cap on the chain, too. The loudspeaker stands in the foot and sounds to the ground. Two keys lie level with its side, and the dock leaves its USB-C port free.

| Part | Ready project | Shapes |
| --- | --- | --- |
| Small test for magnets and loudspeaker, first | [13](../case/print/13-magnet-and-speaker-test-first.3mf) | [trial](../case/pebble_trial.stl) |
| The pebble | [14](../case/print/14-pebble.3mf) | [front](../case/pebble_front.stl), [tray](../case/pebble_tray.stl), [back](../case/pebble_back.stl), [cap](../case/pebble_cap.stl), [keys](../case/pebble_keys.stl) |
| Its dock | [15](../case/print/15-pebble-dock.3mf) | [stand](../case/pebble_stand.stl), [base](../case/dock_base.stl) |

How to put either together: [case/README.md](../case/README.md). The Python that makes each shape lies beside it; `pebble.py` for version 2, `necklace.py`, `wear_battery.py` and `dock.py` for version 1.

## The screen

**First: pages in a row.** Ten slides beside each other, a thin ring of light, two eyes. It worked, but to reach the last page took nine swipes.

![The first screens](screens-version-1.jpg)

**Then: a face of glass, and icons in a circle.** Every page is one tap away. It was quick, and looked like any other round gadget.

![The screens of glass](screens-glass.jpg)

**Now: a figure.** Eight small plush characters on plain black. They listen, think and speak with their whole body, each with its own gestures, voice and chair.

![The eight characters](characters.jpg)

![All screens as they are now](all-screens.jpg)

## What else changed since the first version

- **Quick.** Only what changed is drawn, and the finger always comes first.
- **It is felt.** A small motor for a tap, a question, the start of listening. Tilted, shaken, stroked or laid on its face, it answers to that, too.
- **Talking without a cable.** Through an iPhone, also while its app is closed. Words and sound wait in one row, so nothing is lost while the line wakes.
- **iPhone and Mac at the same time.** The Bluetooth library has room for 8 subscriptions of all devices together and threw out a whole device when they ran out. Now the pendant makes the room itself.
- **The mouse** moves only while a thumb holds it, so that the arm can rest. The wheel is at the rim, and a swipe from there leads back.
- **Music** of a paired iPhone, a timer that is twisted, colours for each lamp, a vivid screen.
- What is said when nobody is near is kept on the card, for later.
- **Cauta's eclipse** is a ninth look beside the characters: [what it does](eclipse.png).
- **Another character rolls in** with the finger instead of jumping, and all pages take its colour. Reminders can be finished or put off, the timer knows work and rest, and there was a page to breathe.

How all of it works inside: [how-it-works.md](how-it-works.md). What was never tried: [What is not done](../README.md#what-is-not-done).

## Version 3: the stone that locks

![Both versions, the hook, and the lock in three steps](../case/lock.png)

Worn for a day, the river stone below fell off its chain: two small magnets are not enough for something that moves. Now the chain itself holds a hook, the hook holds the pendant, and the magnets only pull it into place. The outside got 6 mm narrower. There is also one without the loudspeaker, 8 mm shorter. Print files [19](../case/print/19-lock-first.3mf) (the lock alone, first), [20](../case/print/20-stone-with-lock.3mf), [21](../case/print/21-stone-without-loudspeaker.3mf) and [22](../case/print/22-lock-dock.3mf). Checked by the program, not printed yet.

**The voice** sounded like a robot. Part of that was the program: it made 48,000 samples a second into 16,000 by simple averages, so the sharp part of every "s" came back as a tone that was never there, and at high volume the chip cut the tops off. Now a real filter does it, deep sounds that so small a loudspeaker only rattles with are left out, and nothing is louder than it can be. And with earphones joined to the iPhone the voice comes out there.

**The keys** sank in and stayed there, and the pendant went on listening. Nothing had stopped them on their way in. Now a prong does ([25](../case/print/25-new-keys-for-the-stone.3mf) for a stone that is printed already), the smallest pendant has keys that spring back, and the program closes the microphones by itself when a key is down and nobody speaks for 12 seconds, or after a minute in any case. They stay closed until the key was let go.

## Version 4: the smallest

![The stone before and the two small ones at the same scale](../case/small.png)

A pendant should be small and light. What could go: the cap, the connector, four magnets and the second wall around them. Now the chain runs through the pendant itself. 56 x 73 mm with the loudspeaker ([23](../case/print/23-small-with-speaker.3mf)), 57 x 66 without ([24](../case/print/24-small-without-speaker.3mf)). What it costs: it comes off by the chain's clasp only, and charges by cable. Checked by the program, not printed yet.

## Version 5: the slimmest

![Beside the river stone, from the side, and how the chain keeps it shut](../case/thin.png)

54 x 61 x 19.5 mm, [26](../case/print/26-slimmest.3mf). No loudspeaker, a battery of 5 mm instead of 9.4, and no magnets: the chain goes through the back too and keeps it shut. The voice comes from earphones. What it costs: about half the battery. Checked by the program, not printed yet.

[Other places for battery and loudspeaker](../case/ideas/layouts.png), at the same scale: the battery above the screen instead of behind it makes the pendant 3 mm thinner and much longer, because the plugs on the board still need their height.

![The loudspeaker behind the board and the battery below the screen, with three batteries](../case/ideas/below.png)

Better, and its owner's idea: the loudspeaker lies on the board between its sockets, and the battery sits below the screen, where there is depth for a thick one. Three batteries, at one scale.

## Version 9: the slim river stone

![On the neck, from the side, its back, the band through the edges, on the arm, with the sensor](../case/river.png)

55 x 62 x 20 mm, after its author measured the battery where it really fits: down between the sockets and the brass posts. A [front](../case/print/35-river-front.3mf) and one [back](../case/print/36-river-back.3mf) for the neck and the upper arm: a wide band goes through the back's own two edges, so nothing is added and nothing changed over. Later there is [a back with a window for the pulse sensor](../case/print/37-river-back-with-sensor.3mf). No loudspeaker. Three screws in the board's own posts instead of a plastic lock, and keys that slide straight to the board's buttons. Not printed yet.

## Version 8: the smooth drop, for the neck and the arm

![From all sides, how it goes together, and how its back is printed](../case/smooth.png)

53 x 83 x 20 mm, [29](../case/print/29-smooth-drop.3mf). Its author printed version 7: the two thin hooks and the posts of the keys broke, no key reached the board, the front was rough. Now one stiff tongue holds the back, the keys swing on ribs of the wall, the front curves back all round, and front and back are printed standing, so that no visible face touches the plate.

![From the front, the side and behind; on the arm; the two pins; the sensor's place](../case/arm.png)

[32](../case/print/32-final.3mf) is the same for neck, desk and upper arm, 24 mm thick: a strap runs through the back, hidden from the front, with a place for a pulse sensor above it. Printed, it was too thick, and its four keys were all made for the right side; [34](../case/print/34-corrected-buttons.3mf) has a left and a right one in each pair.

## Version 7: the drop

![Beside the river stone, from the side, and what goes where](../case/drop.png)

53 x 83 x 20 mm, [28](../case/print/28-drop.3mf), after a photo of its author: the USB port above, the loudspeaker behind the screen, the battery upright below it. 6 mm shorter than version 6 with 6 g less plastic, narrow below and round all over. The picture stands with the USB port up from the start. Printed once; its hooks and key posts broke.

**What it can show since then.** Ask for places, things or a way, and a card comes while it speaks: photo, rating with its source, distance, a map with the way. The page Maps took the place of Breathe. The restaurant and its rating in this picture are made up, and a small map stands where its photo would be. Maps: © OpenStreetMap contributors.

![The map around you, a place, the way there](maps.png)

## Version 6: the battery below the screen

![Beside the river stone, from the side, and what goes where](../case/chin.png)

54 x 89 x 20 mm, [27](../case/print/27-battery-below.3mf). Longer than the stone, but 10 mm narrower and 4.6 mm thinner, with the same battery and the loudspeaker. On the way it turned out that Waveshare gives two depths for this board, 6.90 and 7.65 mm. This case takes both. Checked by the program, not printed yet.

## The river stone

![The river stone from three sides](../case/ideas/river-stone.jpg)

The inside of the pebble in a rounder, lopsided outside, 64 x 78 x 24.6 mm. A computer searched the smallest smooth outline around all parts. The check in `stone.py` finds no collision, and it was printed and worn. [Its parts](../case/stone.png), [print file](../case/print/17-river-stone.3mf), and [five other ideas](../case/ideas/pendant-ideas.jpg), which are only pictures.
