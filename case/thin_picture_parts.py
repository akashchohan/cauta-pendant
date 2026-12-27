"""What thin_picture.py and chin_picture.py share: colours, the glass, the chain, the two eyes."""
import numpy as np
import make as m
import pebble as p
import necklace as k
import stone
import draw as page
from draw import DARK, canvas, caption, draw, part, save, svg, turn

O, SAND, NIGHT, SILVER, KEY = (0, 0, 0), (.50, .52, .53), (.055, .062, .062), (.72, .74, .76), (.84, .45, .20)
GLASS = part((lambda x, y, z: m.round_both(m.hyp(x, y) - 23.1, m.between(z, -.55, 1.1), .3), (-25, -25, -.6), (25, 25, 1.2), .35))
def chain(at, h, out, long):
    f = lambda x, y, z: np.hypot(y - at - np.maximum(np.abs(x) - out, 0) ** 1.25 * .95, z - h) * .62 - .62 - .22 * np.cos(x * 2.4)
    return part((lambda x, y, z: m.both(f(x, y, z), np.abs(x) - 33, y - at - long), (-34, at - 3, h - 2.5), (34, at + 42, h + 2.5), .4))
def face(to):
    a, r, u = (to(np.array(v, float)) for v in ([0, 0, -.55], [-1, 0, -.55], [0, 1, -.55])); r, u = r - a, a - u
    svg.append(f'<g transform="matrix({r[0]:.4f} {r[1]:.4f} {u[0]:.4f} {u[1]:.4f} {a[0]:.1f} {a[1]:.1f})">' + ''.join(f'<rect x="{x - 2.6}" y="-6" width="5.2" height="8" rx="2.6" fill="#eaf7ee"/>' for x in (-6.5, 6.5)) + '</g>')
grab = lambda f, lo, hi, h=.32: part((f, lo, hi, h))
