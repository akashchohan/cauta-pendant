# The case

For the Waveshare ESP32-S3-Touch-AMOLED-1.75. Every shape is made by Python with numpy, with its checks for walls and collisions, so other sizes are a number away.

## Which one

| You want | Print | Thick | Time, plastic |
| --- | --- | --- | --- |
| **To try the board in your hand** | `print/1-ring-first.3mf` | | 20 min, 4 g |
| **To wear it without a battery** | `print/3-wear-now.3mf` | 16.6 mm | 32 min, 9 g |
| **To wear it with 1100 mAh** | `print/5-with-battery.3mf` | 23.8 mm | 49 min, 15 g |
| The necklace that comes off its holder | `print/2-all-four-parts.3mf` | 23.6 mm | 52 min, 16 g |

The projects are for Bambu Studio (Bambu Lab A1, 0.4 nozzle, PLA, layers 0.16, no supports). Times are its own estimates. For other printers take the `.stl` files; each lies the way it is printed. For daily wear PETG is better.

**Printed so far:** the first ring; the board fits. All others are checked by the program only.

## With the battery (`wear_battery`)

1. **Check plus and minus** with a meter against the marks beside the BAT socket. The socket is MX1.25; many batteries have a larger JST-PH plug and need a converter. Use only a cell with a protection circuit.
2. Board into the front from behind, glass first.
3. Battery on the tray, sideways between the tall sockets. Do not squeeze it: it swells a little with age.
4. Click the tray in, then the back.

The battery it is made for: 30.5 x 44 x 9.4 mm. Change `BAT` in `necklace.py` for another one and run `python3 wear_battery.py`.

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
```

`make.py` holds the board's sizes and the tools; `neckband.py` and `necklace.py` hold numbers that the others use. The pictures need macOS.

The board's sizes come from [Waveshare's drawing](https://www.waveshare.com/product/esp32-s3-touch-amoled-1.75.htm). The heights of its sockets, keys and USB port were read from the picture, with an error of about 0.3 mm.
