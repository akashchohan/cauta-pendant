#!/usr/bin/env python3
"""Makes necklace_3d.html: the necklace to turn with a finger and to open, in one file that needs no internet. The shapes are
those of necklace.py, so what you see is what is printed.

    python3 necklace_3d.py screen.jpg        a square picture for the glass; without one it stays dark
"""
import sys
sys.dont_write_bytecode = True
import base64, json
from multiprocessing import Pool
from pathlib import Path
import numpy as np
import make as m
import necklace as k
import multiprocessing; multiprocessing.set_start_method("fork")   # the shapes are made once, here
import necklace_picture as p              # also draws necklace.png again
from draw import BOARD, BRASS, DARK, GREY, MINT, WHITE

G = 26                                    # how far the parts go apart
CREASE = np.cos(np.radians(38))           # edges sharper than this stay sharp

def packed(mesh, move=(0, 0, 0)):
    """Three corners a triangle: place in 1/100 mm (16 bits), and the way its surface looks (8 bits)."""
    pts, tris = np.asarray(mesh[0], float) + move, np.asarray(mesh[1])
    face = np.cross(pts[tris[:, 1]] - pts[tris[:, 0]], pts[tris[:, 2]] - pts[tris[:, 0]])
    one = face / (np.linalg.norm(face, axis=1)[:, None] + 1e-12)
    order = np.argsort(tris.ravel(), kind='stable'); owner = np.repeat(np.arange(len(tris)), 3)[order]
    starts = np.searchsorted(tris.ravel()[order], np.arange(len(pts) + 1))
    soft = np.empty((len(tris) * 3, 3))
    for v in range(len(pts)):
        at = order[starts[v]:starts[v + 1]]; near = owner[starts[v]:starts[v + 1]]
        alike = one[near] @ one[near].T > CREASE
        soft[at] = alike @ face[near]
    soft /= np.linalg.norm(soft, axis=1)[:, None] + 1e-12
    where = np.round(pts[tris.ravel()] * 100).astype('<i2'); looks = np.round(soft * 127).astype('i1')
    return {'n': len(where), 'p': base64.b64encode(where.tobytes()).decode(), 'q': base64.b64encode(looks.tobytes()).decode()}

def chain():                              # a short piece of it, through the holder and up
    way = p.curve(p.M([[-70., 88, 24], [-44, 62, 20], [-22, 36, k.TUNNEL_Z], [-10, k.POGO_Y, k.TUNNEL_Z], [10, k.POGO_Y, k.TUNNEL_Z], [22, 36, k.TUNNEL_Z], [44, 62, 20], [70, 88, 24]]), .5)
    return p.rope(way, .9, 10)

def light(one):                           # as few triangles as a screen needs
    return m.slim(np.asarray(one[0], float), np.asarray(one[1]), .06) if len(one[1]) > 9000 else one

items = [
    ('glass', p.GLASS, (0, 0, 0), DARK, -.9, (0, 22, 0)), ('ring', p.shell, (0, 0, 0), WHITE, 0, (0, 33, 7)), ('', p.PADS, p.at_ring, BRASS, 0, None),
    ('board', p.PCB, (0, 0, 0), BOARD, .8, (0, 22, 7)), ('plate', p.plate, (0, 0, 0), MINT, 1.7, (0, 23, 13)), ('your battery', p.part(p.battery), (0, 0, k.SEAT + .3), BRASS, 2.6, (0, 22, k.SEAT + 5)),
    ('vibration motor', p.part(p.motor), (k.MOTOR_UP[0], k.MOTOR_UP[1], k.SEAT - .5), GREY, 2.1, (k.MOTOR_UP[0], k.MOTOR_UP[1] - 5, k.SEAT)), ('back', p.back, (0, 0, 0), MINT, 3.8, (0, 23, k.DEEP)),
    ('holder, stays on the chain', p.holder, (0, 0, 0), WHITE, 5.0, (0, 32, k.TUNNEL_Z)), ('', p.PINS, p.at_holder, BRASS, 5.0, None), ('', chain(), (0, 0, 0), p.SILVER, 5.0, None),
]
with Pool(6) as pool: meshes = pool.map(light, [one[1] for one in items])
items = [(one[0], mesh, *one[2:]) for one, mesh in zip(items, meshes)]
parts = [{'name': name, 'colour': colour, 'away': away * G, 'at': at, 'metal': colour in (BRASS, p.SILVER), **packed(mesh, move)} for name, mesh, move, colour, away, at in items]
screen = 'data:image/jpeg;base64,' + base64.b64encode(Path(sys.argv[1]).read_bytes()).decode() if len(sys.argv) > 1 else ''
size = f'{2 * m.R_OUT:.0f} × {m.R_OUT + k.POGO_Y + k.POGO[1] / 2 + 1.4:.0f} × {k.DEEP:.1f} mm'
page = (m.HERE / 'necklace_3d.template.html').read_text().replace('/*DATA*/null', json.dumps({'parts': parts, 'screen': screen, 'middle': k.DEEP / 2, 'glass': m.GLASS_R}, default=float)).replace('SIZE', size)
(m.HERE / 'necklace_3d.html').write_text(page)
print(f'necklace_3d.html: {len(page) / 1e6:.1f} MB, {sum(one["n"] for one in parts) // 3} triangles, {size}')
