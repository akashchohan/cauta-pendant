# Pendant by Cauta

A small round screen to wear on a chain. It has a face, listens while you hold it, shows and speaks answers, records your day when you ask it to, and is an air mouse, trackpad and keyboard for your computer.

It does no thinking itself. It is the face and ears of an assistant that runs somewhere else, and it is yours to connect: the line it speaks is plain text, and [a small example](tools/host.py) shows how.

![Twelve of its screens](docs/screens.jpg)

**State: a working prototype.** What was measured and what was never tried stands in [What is not done](#what-is-not-done).

## What it does

| On its own | With a computer or phone that answers it |
| --- | --- |
| Air mouse, trackpad, keyboard, volume keys (Bluetooth) | Talk: hold, speak, read and hear the answer |
| Records the day to its card, only when somebody speaks | Today, light, music, devices, suggestions |
| Marks moments with one tap | Questions that need a yes or a no |
| Clock, face, settings, battery | A live, clickable picture of a computer |

![The mouse: its page, in the air, as a trackpad, the keyboard](docs/mouse.jpg)

## What you need

| Part | Note |
| --- | --- |
| [Waveshare ESP32-S3-Touch-AMOLED-1.75](https://www.waveshare.com/product/esp32-s3-touch-amoled-1.75.htm) | Screen, touch, movement chip, two microphones, sound chip, charger |
| USB-C cable that carries data | |
| LiPo battery, 3.7 V, with a protection circuit | Optional. The board's socket is **MX1.25**. The printed case is made for 30.5 x 44 x 9.4 mm (1100 mAh) |
| Small loudspeaker with an MX1.25 plug | Optional. Without it, answers are only shown |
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

1. Swipe to the page **Mouse** and tap **Connect my Mac**.
2. On the computer open the Bluetooth settings, take **Cauta Pendant**, and type the six digits from its screen.
3. Tap **Start**.

**Air:** move your hand. The two large keys press (hold one to drag), the strip between them is the wheel. **Trackpad:** slide, tap to click, tap and slide at once to drag, two fingers tap for the right button or roll the wheel. The page follows your finger, and the button for the speed changes the wheel, too. Below: volume, keyboard, away.

## Use

| Do | What happens |
| --- | --- |
| Hold a finger on the glass, or the button on its side | It listens until you let go |
| Swipe sideways | The next page |
| Press the side button twice | A moment of your day begins or ends |
| Leave it alone, or let it hang | Its face. Others see the eyes, never your things |
| Lift it to your eyes | It wakes and turns the picture round for you |
| Power key, short | Sleep and wake |

## Recording and other people

It never records by itself. Recording begins with a tap on its page, and a red point shows it for as long as it lasts, also when the screen is dark. The files stay on the card until your own program fetches them. Tell people when you record them: in many places the law asks for that, and everywhere it is fair.

## The case

Printable parts, ready projects for Bambu Studio, and the Python that makes every shape are in [case/](case/README.md).

![Worn, from behind, and opened](case/necklace.png)

## What is where

| Folder | What |
| --- | --- |
| `pendant/` | The program (an Arduino sketch), its tests, and the scripts that write it to the board |
| `tools/host.py` | The smallest thing it can talk to |
| `case/` | Shapes, print files, and how to put it together |
| `docs/` | [The line](docs/protocol.md) and [how it works inside](docs/how-it-works.md) |
| `test.sh` | Every test that needs no board, about 20 seconds |

## What is not done

- **A whole day on the battery** was not measured. Once it restarted after the cable was pulled out, and the cause is not known.
- **Real light sleep** is not possible with the ready-made Arduino libraries; it needs a build with ESP-IDF.
- **Phone calls and music** cannot go through it: the ESP32-S3 has Bluetooth LE only.
- There is **no phone app** in this repository. The Bluetooth service is described, and any app may speak to it.
- The page **Claude** and the live computer need a host that serves them. The example does not.
- The scripts are for macOS. The sketch, the tests and the line are not tied to it, but nobody tried them elsewhere.
- The magnets, the ear wire and the parts behind the ear are drawn, not proven.

## Licence

The code, the shapes and the texts are under the [Apache License 2.0](LICENSE). The letters are made from [Montserrat](https://github.com/JulietaUla/Montserrat) and stay under the SIL Open Font License ([OFL.txt](pendant/OFL.txt)). The name Cauta and its logo are not part of the licence.

Made at [CautaLabs](https://github.com/akashchohan/cautalabs). Not connected with Waveshare, Espressif, Apple or Anthropic.
