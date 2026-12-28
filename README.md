# Pendant by Cauta

A small round screen to wear on a chain. It has a face, listens while you hold it, shows and speaks answers, records your day when you ask it to, and is an air mouse, trackpad and keyboard for your computer.

It does no thinking itself. It is the face and ears of an assistant that runs somewhere else, and it is yours to connect: the line it speaks is plain text, and [a small example](tools/host.py) shows how.

![The figure moves, listens, speaks, gets dizzy, and changes who it is](docs/moves.gif)

*How it moves. Drawn on a Mac with the same figure, not filmed.*

![Twelve of its screens](docs/screens.jpg)

[All 42 screens](docs/all-screens.jpg)

**State: a working prototype.** What was measured and what was never tried stands in [What is not done](#what-is-not-done).

## What it does

| On its own | With a computer or phone that answers it |
| --- | --- |
| Air mouse, trackpad, keyboard, volume keys (Bluetooth) | Talk: hold, speak, read and hear the answer |
| Records the day to its card, only when somebody speaks | Today, music, and light: each lamp or all, with colours |
| Marks moments with one tap | Questions that need a yes or a no |
| Says who calls or writes on the iPhone; answers a call or declines it | Messages: your chats, answered by voice, keyboard or a ready answer |
| Eight small plush characters that breathe, wave, listen and talk, each with its own gestures and its own chair; a timer that you twist, settings; a small motor that is felt | Each character talks in its own way and with its own voice |
| It feels it: tilt it and it leans, shake it and it gets dizzy, touch it and it gives way | |

![The mouse: its page, in the air, as a trackpad, the keyboard](docs/mouse.jpg)

## Two versions

| Version 1: round | Version 2: the pebble |
| --- | --- |
| ![Version 1 on its dock](case/dock.png) | ![Version 2, worn, open and in its dock](case/pebble.png) |
| Pegs, latches, a magnetic connector, a dock. Printed in parts; its pegs and latches broke in use | A soft stone with a loudspeaker and magnets, without pegs or latches |

**[How it came about](docs/versions.md)**: both designs with all their 3D files, the screens from the first to now, and what each step taught.

## What you need

| Part | Note |
| --- | --- |
| [Waveshare ESP32-S3-Touch-AMOLED-1.75](https://www.waveshare.com/product/esp32-s3-touch-amoled-1.75.htm) | Screen, touch, movement chip, two microphones, sound chip, charger |
| USB-C cable that carries data | |
| LiPo battery, 3.7 V, with a protection circuit | Optional. The board's socket is **MX1.25**. The printed case is made for 30.5 x 44 x 9.4 mm (1100 mAh) |
| Small loudspeaker with an MX1.25 plug | Optional. Without it, answers are only shown |
| Vibration motor **on a small board with a transistor** | Optional. Never a bare motor: a pin of the chip cannot feed it. See [below](#motor-dock-and-chain) |
| Two or three 8-pin magnetic connectors, an old USB-A cable to cut | Optional, for the dock and the chain |
| microSD card, FAT32 | Optional, for recording |
| A Mac | For building with the scripts here. The sketch itself is an ordinary Arduino sketch |

**Check plus and minus of the battery with a meter before you connect it.** Wire colours are not a rule, and a wrong polarity destroys the board.

## Start

1. Install the [Arduino IDE](https://www.arduino.cc/en/software). In its Boards Manager install **esp32 by Espressif Systems, 4.0.0**. No other library is needed.
2. Double-click **`Start the pendant.command`**, then plug the pendant in.

It keeps a copy of the program the board came with (once, about 5 minutes), builds this one, writes it, and tries every part. To go back to the first program:

```bash
esptool --port PORT write-flash 0 "$HOME/Library/Application Support/Cauta/pendant-as-it-came.bin"
```

In a terminal it is `cd pendant && ./flash.sh`. If the board does not answer, hold its BOOT key while you plug it in.

## Talk to it

```bash
python3 tools/host.py
```

Hold a finger on the glass and speak. The example saves what you said as a sound file and plays it back through the pendant. Put your speech recognition and your model into `answer()`. All the words of the line, by cable and by Bluetooth, are in [docs/protocol.md](docs/protocol.md).

## Use it as a mouse

1. Open **Mouse** among the icons and tap **Connect my Mac**.
2. On the computer open the Bluetooth settings, take **Cauta Pendant**, and type the six digits from its screen.
3. Tap **Start**.

Next time **Call my Mac** is enough. If the computer does not answer within twenty seconds, the page offers **Pair again**: remove Cauta Pendant from the computer's Bluetooth list first, then connect it anew.

**Air:** hold the round key in the middle and move your hand: the pointer follows. Let go, and it stays, so your arm can rest. Tap the key to click, tap and hold at once to drag; the key on the left is the right button, the strip on the right is the wheel. A swipe from the rim leads back, and held by its other side the picture turns over. **Trackpad:** slide, tap to click, tap and slide at once to drag, two fingers tap for the right button or roll the wheel, and the wheel is also at the right rim. The page follows your finger, and the button for the speed changes the wheel, too. Below: volume, keyboard, away.

**Speak to it:** hold the side button and say *click*, *right click*, *double click*, *scroll down*, *copy*, *paste*, *undo*, *new tab*, *next window*, *search*, *louder*, *mute* and the like. Everything else you say is typed. Speech needs a host that writes down what it hears; the mouse itself needs none.

## Use

| Do | What happens |
| --- | --- |
| Hold a finger on Cauta, or hold the button on its side | It listens until you let go, and only then. Waves move with your voice, and with its own |
| Tap while it speaks | You read the answer instead |
| Tap Cauta, or tap the small circle below | All pages as icons in a circle; it stands in the middle, looks around and points. A tap opens one |
| Draw a circle with the finger, there or among the characters and colours | A wheel: what lies in the finger's direction is chosen, and Cauta turns with it. Lift the finger, and it opens |
| Tap Cauta twice | Swipe to the side: another one of the eight, or Cauta's eclipse, rolls in with your finger. A tap keeps it, and every page takes its colour |
| Stroke Cauta to and fro | It is happy, and says so |
| **Messages:** tap a chat, then hold the glass and speak, or tap the keyboard | The words wait in the field until the arrow is tapped. A swipe to the side goes back |
| The iPhone rings | It says who. Red declines, green answers; you speak on the iPhone |
| Swipe, in any direction | One step back: from a page to the icons, from the icons home |
| Press the side button | Home, from everywhere |
| **Music** | A paired iPhone is led straight from here: title, play, next, louder. No app and no computer in between. Without one, the buttons go to your computer |
| **Settings**, Vivid | Strong colours and all the light the glass can give. On from the start. Off, the glass is darker and calmer |
| Hold and talk when nobody is near | It keeps what you say on its card, for later: an amber point shows it |
| **Mood** | Pick who it is: Cauta, Romantic, Funny, Strict, Coach, Chill, Attitude or Wise |
| **Timer** | Turn a finger round the circle, a turn is an hour. Or hold the middle and turn the whole pendant. It starts by itself; a tap pauses it, the X ends it. One tap at 0:00: 25 minutes, and after them it offers five of rest |
| **Today** | Weather and what comes. Tap a line: done, or an hour later. The coloured line is an idea: tap it, and Cauta does it |
| **Maps** | The streets around you. Two buttons find food and coffee nearby, two more go nearer and further away. What was found is a list with small photos: tap one for its card, pull down for the list again, hold anywhere to ask more about it |
| Ask for something: "ramen near me", "show me a red panda" | It answers aloud, and a list comes, three at a time: photo, rating and who gave it, how far. Tap one for its card, *Way* draws the way there, a swipe goes back. For ten minutes Home keeps a key that leads back to what was found last; later it is still in Maps |
| On any map | Move it with a finger. Two fingers, *+* and *−*, or two taps on a place zoom. The round key, the arrow or a swipe from the edge first lead back to the map as it was, then one step back |
| On the map of a way | The two keys above *Start* show how long it takes on foot and by car: tap one, and the map shows that way |
| On that way: **Start** | It leads you step by step on a map: the roads, your way in gold and an arrow where you are, with the way ahead pointing up. Above stands the next turn and how far it is; it shakes and says it, too. Look around with a finger, and after twenty seconds it shows you again. The arrow at the left leads to the whole way, a tap on the words says them again and opens the steps, *End* stops it |
| A reminder rings | *Done*, or *In 10 min*. It waits until you have seen it, and rings also when Cauta is away |
| **Light** | Turn the circle for how bright, tap for on and off; below: which lamp, and its colour |
| Shake it | It gets dizzy. What speaks or rings is silent |
| Lay it on its face | Silent, too |
| Press the side button twice | A moment of your day begins or ends |
| Leave it alone at home | It walks to its chair at the back and sits down, later it sleeps there. It comes when you touch it or talk to it. Shaken, it falls off |
| Leave it alone on a page | The page stays until the glass goes dark. Then it is home again |
| Lift it to your eyes | It wakes and turns the picture round for you |
| Power key, short | Sleep and wake |

## Motor, dock and chain

All of it is optional. A board with nothing on these pins behaves as before.

| Where | Joined to | What for |
| --- | --- | --- |
| Header 3 (3V3), 2 (GND), 7 (GPIO 18) | The motor board's plus, minus, input | A tap, a question, the start of listening are felt. Settings turn it off |
| Header 6 (GPIO 17) | Contacts 2 and 7 of the magnetic connector | Low: it is on its chain or its dock |
| Header 2 (GND) | Contacts 1, 3, 6, 8 | |
| Header 1 (VBUS) | Contacts 4, 5 | 5 V from the dock |

The order is the same from both ends, so a connector that was turned round does no harm. **On the chain** the holder joins contacts 1, 2 and 3 and nothing else; its other solder pins are cut short and covered. **On the dock** 4 and 5 are the cable's 5 V, all others its ground.

![What to solder](case/wiring.png)

- On the dock it is company for the desk and charges.
- Taken off the chain, with its computer near, it opens as a mouse at once.
- Back on the chain or the dock, the mouse closes.

**Before the first use** measure with a meter which wire of the cable carries 5 V, and that contacts 4 and 5 have no connection to the others. **Never feed it from its own USB-C port and from the dock at once.** The older printed dock covers that port, the pebble's leaves it free. The board charges its battery itself. A small USB-C charging module works in place of the cable, only as a socket: its IN+ and IN-, with BAT and OUT left empty; the printed box has no place for it any more.

The dock brings power only. Words still come by Bluetooth or cable.

## Recording and other people

It never records by itself. Recording begins with a tap on its page, and a white point shows it for as long as it lasts, also when the screen is dark. On the battery it pauses while you sleep, and goes on when you get up; the point goes out for that time. The files stay on the card until your own program fetches them. Tell people when you record them: in many places the law asks for that, and everywhere it is fair.

## The case

Printable parts, ready projects for Bambu Studio, and the Python that makes every shape are in [case/](case/README.md).


## What is where

| Folder | What |
| --- | --- |
| `pendant/` | The program (an Arduino sketch), its tests, and the scripts that write it to the board |
| `tools/host.py` | The smallest thing it can talk to |
| `case/` | Shapes, print files, and how to put it together |
| `figure/` | How the eight figures are drawn in 3D and packed (the eclipse is drawn on the board itself) |
| `library/` | Builds Espressif's libraries with sleep switched on, for a longer day on the battery (optional) |
| `docs/` | [The versions](docs/versions.md), [the line](docs/protocol.md), [how it works inside](docs/how-it-works.md) and [what comes next](docs/next.md), with the plan for a camera |
| `test.sh` | Every test that needs no board, about 15 seconds |

## What is not done

- **A phone and a computer at the same time** work together: its author typed on the Mac with it, and answers came through the iPhone, without a cable. Nobody has tried it for days yet.
- **A whole day on the battery** was not measured. Once it restarted after the cable was pulled out, and the cause is not known.
- **Real light sleep** needs libraries that you build once yourself, see [`library/`](library/). With them it sleeps 71 % of the time in the dark (measured); how many hours that gives was not measured yet.
- **The sound of phone calls and music** cannot go through it: the ESP32-S3 has Bluetooth LE only. It leads the iPhone's music and can answer or decline its calls, but the iPhone plays them.
- There is **no phone app** in this repository. The Bluetooth service is described, and any app may speak to it.
- The pages **Claude** and **Messages** and the voices of the characters need a host that serves them. The example does not. The author's host is one more linked device of his WhatsApp, through an unofficial library: WhatsApp does not allow that, and can close an account for it.
- **Maps and cards** need a host that finds them, too: the pendant only shows what it gets. Once the list is there, all eight small photos follow within 2.8 seconds through an iPhone, the first large one after 4.3 seconds, and a new map takes about 2.2 seconds (measured once each on a desk, in silence, never in the street; while it also speaks they take longer). A place without a photo of its own shows the logo of its chain, or a small map with the place on it, never somebody else's picture. Ratings are only as good as their source, which stands beside them. Directions need a host that knows the place of your phone at every moment. The board has no compass: while you stand still, the arrow points along the way, not where you look. They were tried with a pretended walk and a pretended drive along real streets, and on a desk through an iPhone in the background; nobody has walked with them yet.
- **Messages and calls** are tested on the Mac only. Nobody has answered a real call on the pendant yet.
- The scripts are for macOS. The sketch, the tests and the line are not tied to it, but nobody tried them elsewhere.
- The magnets, the ear wire and the parts behind the ear are drawn, not proven.
- **The pebble case:** only its small test piece was tried by hand so far. Slicers may warn of a “floating cantilever” in the cap: that is the roof of the chain's tunnel, 1.6 mm wide and held on both sides. It needs no support. The screen was never compared outside, and nobody measured what the vivid mode costs the battery.
- **The motor, the dock and the chain's holder** are written, drawn and checked by the program. Nobody has built them yet.

## Licence

The code, the shapes and the texts are under the [Apache License 2.0](LICENSE). The letters are made from [Montserrat](https://github.com/JulietaUla/Montserrat) and stay under the SIL Open Font License ([OFL.txt](pendant/OFL.txt)). The name Cauta and its logo are not part of the licence.

Made at [CautaLabs](https://github.com/akashchohan/cautalabs). Not connected with Waveshare, Espressif, Apple or Anthropic.
