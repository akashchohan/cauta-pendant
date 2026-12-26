#!/usr/bin/env python3
"""Draws wiring.png: what is soldered to what, for the pendant, the dock and the chain. Needs macOS, see draw.py."""
import sys
sys.dont_write_bytecode = True
from draw import canvas, save, svg, text

RED, BLACK, GREEN, BLUE, SOFT, LINE = '#ff6b6b', '#9fb0a8', '#5fe3a1', '#7cc4ff', '#8fb5a4', '#2c4a3f'
def box(x, y, w, h, fill='#0f1f19', edge=LINE, r=16): svg.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}" fill="{fill}" stroke="{edge}" stroke-width="1.6"/>')
def wire(points, colour): svg.append(f'<path d="M{" L".join(f"{x} {y}" for x, y in points)}" fill="none" stroke="{colour}" stroke-width="5" stroke-linejoin="round" stroke-linecap="round"/>')
def dot(x, y, colour, r=5): svg.append(f'<circle cx="{x}" cy="{y}" r="{r}" fill="{colour}"/>')
def dash(points, colour): svg.append(f'<path d="M{" L".join(f"{x} {y}" for x, y in points)}" fill="none" stroke="{colour}" stroke-width="3" stroke-dasharray="3 8" stroke-linecap="round"/>')

STEP = 46
def connector(x, y, title, spring, colours):      # eight contacts, 1 to 8; gives their places
    box(x - 60, y - 30, 7 * STEP + 120, 60, '#050807', '#3a5b4e', 10)
    for side in (x - 38, x + 7 * STEP + 38): svg.append(f'<rect x="{side - 11}" y="{y - 16}" width="22" height="32" rx="4" fill="#4a5a54"/>')
    out = []
    for n, colour in enumerate(colours):
        at = x + n * STEP; dot(at, y, '#e8c47a', 13 if spring else 12); dot(at, y, '#050807' if not spring else '#8a6d34', 5 if spring else 0); text(at, y + 60, str(n + 1), 20, colour or '#5b7068', 'middle', 600); out.append(at)
    text(x + 3.5 * STEP, y + 92, title, 18, '#a9cdbc')
    return out

img = canvas(((450, 420, 520), (1350, 420, 520), (900, 980, 700)))
text(60, 66, 'What to solder', 34, '#eafff5', 'start', 500)
text(60, 98, 'The order is the same from both ends, so it does not matter from which side you count.', 19, SOFT, 'start')

# ---- the pendant
text(60, 160, '1  In the pendant', 25, '#eafff5', 'start', 500); text(60, 188, 'the half with the flat contacts', 18, SOFT, 'start')
MAP = [BLACK, GREEN, BLACK, RED, RED, BLACK, GREEN, BLACK]
box(90, 218, 700, 92); text(440, 246, 'the board’s small 8-pin socket (names stand on the board)', 17, SOFT)
PINS = ['VBUS', 'GND', '3V3', 'TX/RX', 'RX/TX', '17', '18', '16']; at = {}
for n, name in enumerate(PINS):
    x = 146 + n * 84; at[n] = x; c = {0: RED, 1: BLACK, 5: GREEN}.get(n, '#5b7068'); dot(x, 296, c, 9); text(x, 278, name, 18, c, 'middle', 600)
A = connector(280, 520, 'connector in the pendant', False, MAP)
wire([(at[0], 296), (at[0], 440), (A[4], 440), (A[4], 520)], RED); wire([(A[3], 440), (A[3], 520)], RED)
wire([(at[1], 296), (at[1], 400), (A[7], 400), (A[7], 520)], BLACK)
for n in (0, 2, 5): wire([(A[n], 400), (A[n], 520)], BLACK)
wire([(at[5], 296), (at[5], 360), (A[6], 360), (A[6], 520)], GREEN); wire([(A[6], 360), (A[1], 360), (A[1], 520)], GREEN)
for n in range(8): dot(A[n], 520, '#e8c47a', 8)
for x, y, c in ((A[3], 440, RED), (A[0], 400, BLACK), (A[2], 400, BLACK), (A[5], 400, BLACK), (A[6], 360, GREEN)): dot(x, y, c, 7)

# ---- the dock
text(960, 160, '2  In the dock', 25, '#eafff5', 'start', 500); text(960, 188, 'the half with the spring pins, and a cut USB-A cable', 18, SOFT, 'start')
box(1010, 218, 150, 62, '#16231e'); text(1085, 256, 'USB-A plug', 18, '#dff5ea'); wire([(1160, 249), (1250, 249)], '#4a5a54'); box(1250, 226, 40, 46, '#4a5a54', '#4a5a54', 6)
B = connector(1220, 520, 'connector in the dock', True, [BLACK, BLACK, BLACK, RED, RED, BLACK, BLACK, BLACK])
wire([(1290, 238), (B[4], 238), (B[4], 520)], RED); wire([(B[4], 440), (B[3], 440), (B[3], 520)], RED)
wire([(1290, 260), (1320, 260), (1320, 400), (B[7], 400), (B[7], 520)], BLACK); wire([(1320, 400), (B[0], 400), (B[0], 520)], BLACK)
for n in (1, 2, 5, 6): wire([(B[n], 400), (B[n], 520)], BLACK)
for n in range(8): dot(B[n], 520, '#e8c47a', 8)
for x, y, c in ((B[4], 440, RED), (1320, 400, BLACK)) + tuple((B[n], 400, BLACK) for n in (1, 2, 5, 6)): dot(x, y, c, 7)
text(B[4] + 18, 330, '5 V (often red)', 18, RED, 'start'); text(1230, 380, 'ground (often black)', 18, BLACK, 'end'); text(B[4] + 18, 356, 'white and green: cut off and tape', 16, SOFT, 'start')

# ---- the chain
text(60, 700, '3  In the chain’s holder', 25, '#eafff5', 'start', 500); text(60, 728, 'a second half with spring pins. No cable, only 1, 2 and 3 joined', 18, SOFT, 'start')
C = connector(280, 830, 'connector in the holder', True, [BLACK, BLACK, BLACK, None, None, None, None, None])
wire([(C[0], 830), (C[0], 775), (C[2], 775), (C[2], 830)], BLACK); wire([(C[1], 775), (C[1], 830)], BLACK); dot(C[1], 775, BLACK, 7)
for n in range(3): dot(C[n], 830, '#e8c47a', 8)
text(C[3] - 10, 780, '4 to 8: cut short, covered', 17, SOFT, 'start')

# ---- before the first use
text(960, 700, 'Before you plug it in', 25, '#eafff5', 'start', 500)
for n, line in enumerate(('Take a cable with the large USB-A plug. From a USB-C plug no current may come.', 'Colours are not a rule: find 5 V and ground with a meter.', 'Put the two halves together before you glue: they must snap by themselves.',
                          'Meter: contacts 4 and 5 have no connection to the others.', 'Never charge through the pendant’s own USB-C at the same time.', 'No chain or coin on the dock’s pins: they carry 5 V.')):
    dot(970, 734 + n * 31, GREEN, 4); text(988, 740 + n * 31, line, 18, '#c5ddd2', 'start')

# ---- later
text(60, 990, 'Kept free for later', 25, '#eafff5', 'start', 500)
for n, (name, where, how) in enumerate((('Bone transducer', 'socket SPK, 2 wires', 'in place of the loudspeaker; 8 ohms'), ('Separate mic', '3V3, GND, TX, RX, 16', 'a digital one (I2S)'), ('Piezo disc, jaw or ear', '3V3, GND, 16', 'with a small amplifier; not with the mic'), ('Their thin wire', 'two marks on the case', 'drill 2 mm, top left or right'))):
    x = 60 + n * 430; box(x, 1016, 400, 122); text(x + 22, 1050, name, 21, BLUE, 'start', 600); text(x + 22, 1080, where, 18, '#dff5ea', 'start'); text(x + 22, 1108, how, 17, SOFT, 'start')
text(60, 1174, 'These need new lines in the program, too. Nothing of it is built or tried yet.', 17, SOFT, 'start')
save(img, 'wiring.png')
