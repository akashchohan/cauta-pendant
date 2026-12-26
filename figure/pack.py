"""Cauta's movements as pictures for the pendant: python3 pack.py [name] writes build/NAME.fig, which flash.sh puts beside the program.

The file, all numbers little: "FIG2", a check (4 bytes), how many clips and frames (u16), 256 colours as the glass wants them (u16).
A clip: first frame, frames of its way in, frames of its round, kind (u16; 0: there and back, 1: round and round, 2: once; further ones: how many frames lie beside each).
A frame (20 bytes): first row, rows, base (i16, -1: none), left, right, 0 (i16), where its rows are (u32), 0 (u32). It is drawn on top of its base.
A row: first column, points (u16), where its points are (u32). A point is one byte, a colour."""
import math, struct, sys, zlib
import numpy as np
from figure import BUILD, numbers, render
S = 466; VIEW = dict(span=3.6, cy=.03); SMALL = dict(span=6.0, cy=-.20)
LEVELS = 15
def way(n, soft=.72):  # from 0 to 1 like something on a spring, quick at first
    out = []
    for i in range(1, n + 1): t = i / n; out.append(1 - math.exp(-5.2 * t) * math.cos(5.2 * t * (1 - soft) * 1.9))
    return [v + (1 - out[-1]) * (i + 1) / n for i, v in enumerate(out)]
def rest(b): return dict(breath=b, squash=1 + .007 * b, roll=.012 * b, arml=.42 + .028 * b, armr=.42 + .022 * b, glow=.25)
def between(a, b, k):
    a, b = dict(BASE, **a), dict(BASE, **b); return {n: a[n] + (b[n] - a[n]) * k for n in a if n not in ('span', 'cx', 'cy')}
from figure import USUAL
BASE = dict(USUAL, **rest(0))
def clips():
    """(name, kind, frames on the way, frames of the round, what lies beside each frame of the round)"""
    level = lambda i: rest(-1 + 2 * i / (LEVELS - 1))
    yield "rest", 0, [], [level(i) for i in range(LEVELS)], [dict(lidl=.45, lidr=.45), dict(lidl=1, lidr=1)]
    for name, aim in (("left", dict(yaw=.36, roll=-.05, lookx=-.6)), ("right", dict(yaw=-.36, roll=.05, lookx=.6)), ("up", dict(pitch=.17, yaw=-.10, looky=.7, roll=.04)), ("curious", dict(roll=.20, pitch=.05, yaw=-.12, lookx=.3, looky=.1))):
        yield name, 0, [between({}, aim, k) for k in way(7)], [aim], []
    hello = dict(armr=2.35, elbowr=.5, roll=-.10, smile=.016, open=.075, wide=.074)
    yield "hello", 1, [between({}, hello, k) for k in way(8)], [dict(hello, armr=2.35 + .27 * math.sin(i * math.tau / 14), roll=-.10 + .02 * math.sin(i * math.tau / 14 + 1)) for i in range(14)], []
    hear = dict(roll=.17, lean=.03, armr=2.45, elbowr=.55, glow=1, lookx=.25, looky=.2, smile=.02, wide=.042)
    yield "listens", 0, [between({}, hear, k) for k in way(7)], [dict(hear, breath=i / 7, squash=1 + .010 * i / 7, roll=.17 + .035 * i / 7, glow=1 - .35 * i / 7, armr=2.45 + .04 * i / 7) for i in range(8)], [dict(lidl=1, lidr=1)]
    think = dict(yaw=.18, looky=.7, pitch=.13, glow=.6, arml=.55, elbowl=-2.0, fwdl=.5, smile=.012, wide=.040)
    yield "thinks", 0, [between({}, think, k) for k in way(8)], [dict(think, yaw=.18 - .40 * (.5 - .5 * math.cos(i / 13 * math.pi)), roll=-.04 + .08 * i / 13, lookx=-.3 + .7 * i / 13, glow=.45 + .4 * math.sin(i / 13 * math.pi)) for i in range(14)], [dict(lidl=1, lidr=1)]
    talk = dict(glow=.9, arml=.75, armr=.75, elbowl=-.5, elbowr=-.5, fwdl=.5, fwdr=.5, smile=.022, wide=.062)
    yield "speaks", 1, [between({}, talk, k) for k in way(6)], [dict(talk, arml=.75 + .17 * math.sin(i * math.tau / 24), armr=.75 + .17 * math.sin(i * math.tau / 24 + 2) - .17 * math.sin(2), pitch=.035 * math.sin(i * math.tau / 24), roll=.03 * math.sin(i * math.tau / 24)) for i in range(24)], [dict(open=.026), dict(open=.050), dict(open=.078, wide=.056), dict(open=.105, wide=.052)]
    whoa = dict(arml=1.35, armr=1.35, open=.062, wide=.036, smile=-.022, looky=.8)
    yield "dizzy", 1, [between({}, whoa, k) for k in way(4)], [dict(whoa, lookx=1.1 * math.sin(i * math.tau / 12), looky=.8 * math.cos(i * math.tau / 12), roll=.09 * math.sin(i * math.tau / 12), arml=1.35 + .15 * math.sin(i * math.tau / 12), armr=1.35 - .15 * math.sin(i * math.tau / 12)) for i in range(12)], []
    sleep = dict(lidl=1, lidr=1, pitch=-.16, roll=.10, glow=.05, arml=.30, armr=.30, smile=.018, wide=.045)
    yield "sleeps", 0, [between({}, sleep, k) for k in way(8, .95)], [dict(sleep, breath=2.2 * i / 9, squash=1 + .016 * i / 9, pitch=-.16 + .03 * i / 9) for i in range(10)], []
    joy = dict(arml=2.45, armr=2.45, elbowl=.3, elbowr=.3, smile=.016, open=.085, wide=.080, glow=.8)
    yield "joy", 1, [between({}, joy, k) for k in way(6)], [dict(joy, hop=.10 * abs(math.sin(i * math.pi / 12)), squash=1 - .055 * abs(math.cos(i * math.pi / 12)) ** 6 + .02 * abs(math.sin(i * math.pi / 12)), arml=2.45 + .20 * math.sin(i * math.tau / 12), armr=2.45 + .20 * math.sin(i * math.tau / 12)) for i in range(12)], []
    glad = dict(lidl=0, smile=.052, wide=.074, roll=.09, glow=.8, arml=.62, armr=.62, squash=1.012)
    yield "glad", 0, [between({}, glad, k) for k in way(6)], [dict(glad, roll=.09 - .18 * i / 9) for i in range(10)], [dict(lidl=1, lidr=1)]
    points = [] # in the menu it points at what the finger is on: to all sides, three steps from one to the next
    for i in range(27):
        a = i / 27 * math.tau; x, y = math.sin(a), math.cos(a); side = "armr" if x >= 0 else "arml"; high = math.acos(max(-1, min(1, -y))) # 0: straight down
        p = dict(yaw=-.42 * x, pitch=.17 * y, roll=.06 * x, lookx=.6 * x, looky=.6 * y, glow=.8); near = min(1, abs(x) * 2.2)
        p[side] = .42 + (min(2.6, max(.55, high)) - .42) * near if y < .8 else .42 + (2.5 - .42) * near; p["elbow" + side[-1]] = .1 + .25 * (high > 1.8); p["fwd" + side[-1]] = .10 + .35 * (1 - near); points.append(dict(p, **SMALL))
    yield "points", 1, [], points, []
    yield "small", 0, [], [dict(rest(0), **SMALL)], [dict(lidl=1, lidr=1)]
def make(name="cauta", passes=28):
    clip, rows = [], []
    for title, kind, into, loop, beside in clips():
        clip.append((title, len(rows), len(into), len(loop), kind, len(beside))); rows += into + loop + [dict(p, **b) for p in loop for b in beside]
    mids = {c[0]: c for c in clip}; middle = mids["rest"][1] + LEVELS // 2
    all_ = render([numbers(name, **{**BASE, **VIEW, **p}) for p in rows], S, passes)[..., :3]
    points = ((all_[..., 0].astype(np.uint16) + 4).clip(0, 255) >> 3 << 11) | ((all_[..., 1].astype(np.uint16) + 2).clip(0, 255) >> 2 << 5) | ((all_[..., 2].astype(np.uint16) + 4).clip(0, 255) >> 3); points[all_.max(-1) < 7] = 0
    # 255 colours that lie near all of it, weighed by how often they are there
    used, many = np.unique(points[::3], return_counts=True); keep = used != 0; used, many = used[keep], many[keep].astype(float) ** .6
    rgb = lambda p: np.stack([(p >> 11) * 8.2 * .8, (p >> 5 & 63) * 4.05 * 1.1, (p & 31) * 8.2 * .7], -1).astype(np.float32); at = rgb(used); rng = np.random.default_rng(1)
    mid = at[rng.choice(len(at), 255, False, many / many.sum())]
    for _ in range(40):
        near = ((at[:, None] - mid[None]) ** 2).sum(-1).argmin(1); weight = np.bincount(near, many, 255); new = np.stack([np.bincount(near, many * at[:, k], 255) for k in range(3)], -1) / np.maximum(weight, 1e-9)[:, None]; mid = np.where(weight[:, None] > 0, new, at[rng.integers(len(at), size=255)])
    near = ((at[:, None] - mid[None]) ** 2).sum(-1).argmin(1); off = np.sqrt(((at - mid[near]) ** 2).sum(-1)); r, g, b = mid[:, 0] / .8 / 8.2, mid[:, 1] / 1.1 / 4.05, mid[:, 2] / .7 / 8.2
    colours = np.concatenate([[0], (np.rint(r).astype(int).clip(0, 31) << 11 | np.rint(g).astype(int).clip(0, 63) << 5 | np.rint(b).astype(int).clip(0, 31))]).astype(np.uint16)
    table = np.zeros(65536, np.uint8); table[used] = near + 1; rest_ = np.setdiff1d(np.unique(points), used); rest_ = rest_[rest_ != 0]
    if len(rest_): table[rest_] = ((rgb(rest_)[:, None] - mid[None]) ** 2).sum(-1).argmin(1) + 1
    index = table[points]
    base = {}
    for title, first, into, loop, kind, beside in clip: # what may lie below each
        for i in range(into + loop): base[first + i] = [middle] if title not in ("rest", "points", "small") and first + i != middle else []
        for i in range(loop * beside): base[first + into + loop + i] = [first + into + i // beside]
    def spans(a, under=None):
        out = []
        for y in range(S):
            is_ = np.flatnonzero(a[y] if under is None else a[y] != under[y]); out.append((0, 0) if not len(is_) else (int(is_[0]), int(is_[-1] - is_[0] + 1)))
        return out
    heads, body, where = [], bytearray(), 0; rowsAt = bytearray(); chosen = []
    for k in range(len(rows)):
        full = spans(index[k]); best, under = full, -1
        for b in base[k]:
            alike = np.abs(all_[k].astype(np.int16) - all_[b]).max(-1) < 9; mine = np.where(alike, index[b], index[k]); s = spans(mine, index[b])
            if chosen[b] == -1 and (sum(n for _, n in s) < .8 * sum(n for _, n in full) or k - middle == 0): best, under, made = s, b, mine
            elif chosen[b] != -1 and sum(n for _, n in s) < .5 * sum(n for _, n in full): best, under, made = s, b, mine
        chosen.append(under); index[k] = made if under >= 0 else index[k]; ys = [y for y, (_, n) in enumerate(best) if n]; y0, y1 = (min(ys), max(ys) + 1) if ys else (0, 0)
        left = min((x for x, n in best if n), default=0); right = max((x + n for x, n in best if n), default=0)
        heads.append((y0, y1 - y0, under, left, right, len(rowsAt)))
        for y in range(y0, y1): x, n = best[y]; rowsAt += struct.pack("<HHI", x, n, len(body)); body += index[k][y, x:x + n].tobytes()
    head = 12 + 512 + 12 * len(clip) + 20 * len(rows); out = bytearray()
    for title, first, into, loop, kind, beside in clip: out += struct.pack("<6H", first, into, loop, kind, beside, 0)
    for y0, n, under, left, right, at_ in heads: out += struct.pack("<6hII", y0, n, under, left, right, 0, head + at_, 0)
    colour = colours.byteswap().tobytes(); start = head + len(rowsAt); packed = bytearray(rowsAt)
    for i in range(0, len(packed), 8): struct.pack_into("<I", packed, i + 4, start + struct.unpack_from("<I", packed, i + 4)[0])
    data = colour + bytes(out) + bytes(packed) + bytes(body); file = b"FIG2" + struct.pack("<IHH", zlib.crc32(data), len(clip), len(rows)) + data; (BUILD / f"{name}.fig").write_bytes(file)
    big = [i for i, c in enumerate(clip) if c[0] not in ("points", "small")]; ext = lambda f: (min(f(h) for h in heads[:clip[-2][1]] if h[1]))
    print(f"{name}: {len(rows)} pictures, {len(file) / 1e6:.2f} MB, colours off by {np.average(off, weights=many):.1f} of 255; rows {ext(lambda h: h[0])} to {-ext(lambda h: -h[0] - h[1])}, columns {ext(lambda h: h[3])} to {-ext(lambda h: -h[4])}")
    size = [sum(struct.unpack_from("<H", rowsAt, h[5] + 8 * r + 2)[0] for r in range(h[1])) for h in heads]
    for i, c in enumerate(clip): print(sum(size[c[1]:c[1] + c[2] + c[3] * (1 + c[5])]) // 1000, "KB", f"  {i} {c[0]:8s} first {c[1]:3d} way {c[2]:2d} round {c[3]:2d} kind {c[4]} beside {c[5]}")
    return index, colours, clip
if __name__ == "__main__":
    index, colours, clip = make(*sys.argv[1:2])
    from PIL import Image; v = colours[index]; pic = lambda k: Image.fromarray(np.stack([(v[k] >> 11) * 255 // 31, (v[k] >> 5 & 63) * 255 // 63, (v[k] & 31) * 255 // 31], -1).astype(np.uint8))
    shown = [c[1] + c[2] + (c[3] // 2 if c[0] != "rest" else 8) for c in clip] + [LEVELS + 8 * 2 + 1, clip[7][1] + 6 + 24 + 4 * 3 + 2, clip[-2][1] + 0, clip[-2][1] + 4, clip[-2][1] + 9]
    s = Image.new("RGB", (6 * 330, 3 * 330)); [s.paste(pic(k).crop((68, 70, 398, 400)), (i % 6 * 330, i // 6 * 330)) for i, k in enumerate(shown)]; s.save(BUILD / "movements.png")
