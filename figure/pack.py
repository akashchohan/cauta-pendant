"""Cauta's movements as pictures for the pendant: python3 pack.py [name] writes build/NAME.fig, which flash.sh puts beside the program.

The file, all numbers little: "FIG2", a check (4 bytes), how many clips and frames (u16), 256 colours as the glass wants them (u16).
A clip: first frame, frames of its way in, frames of its round, kind (u16; 0: there and back, 1: round and round, 2: once; further ones: how many frames lie beside each).
A frame (20 bytes): first row, rows, base (i16, -1: none), left, right, 0 (i16), where its rows are (u32), 0 (u32). It is drawn on top of its base.
A row: first column, points (u16), where its points are (u32). A point is one byte, a colour."""
import math, struct, sys, zlib
import numpy as np
from figure import BUILD, USUAL, WHO, numbers, render
S = 466; VIEW = dict(span=3.72, cy=.065); SMALL = dict(span=6.0, cy=-.20)
LEVELS = 7; COLOURS = 150 # fewer colours pack better, and in the pile nobody sees it
CHAIR, STAND = dict(chair=2.9), 1.75 # where its chair stands, and how far back the figure is when it has just stood up
# How each stands when it does nothing, and what it does in its own way. All else is in figure.py
STANDS = dict(romantic=dict(roll=.05, arml=.34, armr=.34, fwdl=.80, fwdr=.80, elbowl=-1.05, elbowr=-1.05), funny=dict(roll=-.06, arml=.62, armr=.50, elbowl=.2, elbowr=.2, open=.050), strict=dict(arml=.16, armr=.16), coach=dict(arml=.95, armr=.95, elbowl=-1.9, elbowr=-1.9, fwdl=.25, fwdr=.25, open=.0, smile=.034),
              chill=dict(roll=.07, arml=.30, armr=.30), attitude=dict(yaw=-.10, roll=-.05, arml=.95, armr=.36, elbowl=-1.9), wise=dict(arml=.28, armr=.28, fwdl=.55, fwdr=.55, elbowl=-.7, elbowr=-.7))
def way(n, over=.05):  # from 0 to 1: it starts softly, goes a little too far, and settles
    return [min(1, t * t * (3 - 2 * t) ** 1.15) + over * math.sin(t * math.pi) * (t > .55) if i < n else 1 for i in range(1, n + 1) for t in [i / n]]
def arm(side, up, elbow=.1, fwd=.10): return {"arm" + side: up, "elbow" + side: elbow, "fwd" + side: fwd}
def clips(name):
    """(name, kind, frames on the way, frames of the round, what lies beside each frame of the round)"""
    own = {**USUAL, **WHO[name][3], **STANDS.get(name, {})}; own.update(glow=.25); own = {k: v for k, v in own.items() if k not in ("who", "span", "cx", "cy")}
    wave = lambda i, n, at=0: math.sin(i * math.tau / n + at); shut = [dict(lidl=1, lidr=1)]; sleepy = max(own["lidl"], own["lidr"]); calm = name in ("strict", "chill", "wise", "attitude"); smiles = name not in ("strict",)
    def like(**p): # a pose: what is not named stays its own. Its lids stay as heavy as they are
        q = {**own, **p}
        for lid in ("lidl", "lidr"):
            if p.get(lid) != 1: q[lid] = max(own[lid] * (.55 if p.get("awake") else 1), p.get(lid, 0))
        q.pop("awake", None); return q
    def between(a, b, k): return {n: a[n] + (b[n] - a[n]) * k for n in own}
    def to(aim, n): return [between(own, aim, k) for k in way(n)]
    def rest(b): return like(breath=b, squash=1 + .007 * b, roll=own["roll"] + .012 * b, arml=own["arml"] + .028 * b, armr=own["armr"] + .022 * b)
    half = [dict(lidl=max(.45, min(.8, sleepy + .25)), lidr=max(.45, min(.8, sleepy + .25)))] + shut
    yield "rest", 0, [], [rest(-1 + 2 * i / (LEVELS - 1)) for i in range(LEVELS)], half
    for n_, aim in (("left", like(yaw=.36, roll=-.05, lookx=-.6)), ("right", like(yaw=-.36, roll=.05, lookx=.6)), ("curious", like(roll=.20, pitch=.05, yaw=-.12, lookx=.3, looky=.1, awake=1))): yield n_, 0, to(aim, 4), [aim], []
    N = 8
    hi = dict(cauta=2.35, romantic=2.2, funny=2.5, strict=1.75, coach=2.45, chill=1.55, attitude=1.7, wise=1.6)[name]; swing = dict(strict=.05, chill=.14, attitude=.12, wise=.12, funny=.36).get(name, .27)
    hello = lambda i: like(**arm("r", hi + swing * wave(i, N), .5 if hi > 2 else .9), roll=-.10 + .02 * wave(i, N, 1), awake=1, **(dict(smile=.016, open=.075, wide=.074) if not calm else dict(smile=own["smile"] + .010 * smiles)))
    yield "hello", 1, to(hello(0), 5), [hello(i) for i in range(N)], []
    hear = lambda i: like(**arm("r", 2.45 + .04 * i / 4, .55), roll=.17 + .035 * i / 4, lean=.03, glow=1 - .35 * i / 4, lookx=.25, looky=.2, smile=min(own["smile"], .02), open=0, wide=.042, breath=i / 4, squash=1 + .010 * i / 4, awake=1)
    yield "listens", 0, to(hear(0), 5), [hear(i * 4 / 3) for i in range(4)], shut
    think = lambda i: like(**arm("l", .55, -2.0, .5), yaw=.18 - .40 * (.5 - .5 * math.cos(i / 7 * math.pi)), roll=-.04 + .08 * i / 7, lookx=-.3 + .7 * i / 7, looky=.7, pitch=.13, open=0, smile=min(own["smile"], .012), wide=.040, glow=.45 + .4 * math.sin(i / 7 * math.pi))
    yield "thinks", 0, to(think(0), 5), [think(i * 7 / 5) for i in range(6)], shut
    n = 10; much = dict(strict=.35, chill=.5, wise=.7, funny=1.5, coach=1.35, attitude=.8).get(name, 1); say = lambda i: like(**arm("l", .75 + .17 * much * wave(i, n), -.5, .5), **arm("r", .75 + .17 * much * (wave(i, n, 2) - math.sin(2)), -.5, .5), glow=.9, open=0, smile=.022 if smiles else .004, wide=.062, pitch=.035 * much * wave(i, n), roll=.03 * much * wave(i, n), awake=1)
    yield "speaks", 1, to(say(0), 4), [say(i) for i in range(n)], [dict(open=.026), dict(open=.050), dict(open=.078, wide=.056), dict(open=.105, wide=.052)]
    n8 = 7; whoa = lambda i: like(**arm("l", 1.35 + .15 * wave(i, n8)), **arm("r", 1.35 - .15 * wave(i, n8)), open=.062, wide=.036, smile=-.022, lookx=1.1 * wave(i, n8), looky=.8 * math.cos(i * math.tau / n8), roll=.09 * wave(i, n8), awake=1)
    yield "dizzy", 1, to(whoa(0), 3), [whoa(i) for i in range(n8)], []
    jump = dict(strict=.03, chill=.04, wise=.04, attitude=.05).get(name, .10); joy = lambda i: like(**arm("l", 2.45 + .20 * wave(i, 6), .3), **arm("r", 2.45 + .20 * wave(i, 6), .3), smile=.016, open=.085 if jump > .08 else .045, wide=.080, glow=.8, hop=jump * abs(math.sin(i * math.pi / 6)), squash=1 - .055 * abs(math.cos(i * math.pi / 6)) ** 6 + .02 * abs(math.sin(i * math.pi / 6)), awake=1)
    yield "joy", 1, to(joy(0), 3), [joy(i) for i in range(6)], []
    glad = lambda i: like(smile=own["smile"] + .012, wide=own["wide"] + .010, open=0, roll=.09 - .18 * i / 2, glow=.8, squash=1.012); yield "glad", 0, to(glad(0), 3), [glad(0)], shut
    # its chair, at the back: it walks there, sits, looks about, sleeps, and falls off when it is shaken
    lap = {**arm("l", .62, .1, .55), **arm("r", .62, .1, .55)}
    if name == "coach": lap = {**arm("l", .95, -1.9, .25), **arm("r", .62, .1, .55)}
    if name in ("chill", "attitude"): lap = {**arm("l", .95, .15, .25), **arm("r", .95, .15, .25)}
    if name in ("romantic", "wise"): lap = {**arm("l", .34, -1.0, .8), **arm("r", .34, -1.0, .8)}
    seat = lambda **p: like(**{**CHAIR, **lap, "depth": 2.85, "sit": 1, "hop": .25, "roll": .04, "glow": .2, **p}); stood = like(**CHAIR, depth=STAND); steps = 7
    back = [{**like(**CHAIR, depth=STAND * i / steps, step=.42 * math.sin(i * math.pi / 2 + .6) if i < steps else 0, hop=.018 * (i % 2), roll=own["roll"] + (.035 if i % 2 else -.035)), "dim": min(1, i / 4)} for i in range(1, steps + 1)]
    down = [{**between({**own, **stood}, {**own, **seat()}, k), **CHAIR, "hop": .25 * k + .16 * math.sin(k * math.pi), "squash": 1 - .05 * (k == 1)} for k in (.30, .68, 1)]
    m = 5; yield "sits", 0, back + down, [seat(breath=1.6 * i / (m - 1), squash=1 + .010 * i / (m - 1), roll=.04 - .02 * i / (m - 1)) for i in range(m)], shut
    yield "sleeps", 0, [between({**own, **seat()}, {**own, **seat(lidl=1, lidr=1, pitch=-.15, roll=.13)}, k) | dict(lidl=1, lidr=1) for k in (.4, .8)], [seat(lidl=1, lidr=1, pitch=-.15 + .03 * i / 3, roll=.13, open=0, glow=.05, smile=max(.012, own["smile"] * .5), breath=2.2 * i / 3, squash=1 + .016 * i / 3) for i in range(4)], []
    oh = dict(open=.062, wide=.036, smile=-.022, awake=1); fall = []
    for i in range(1, 7): # off the edge, through the air, and down on its bottom
        k = i / 6; fall.append(seat(**{**arm("l", .8 + 1.5 * math.sin(k * 2.6), .3), **arm("r", .8 + 1.5 * math.sin(k * 2.2), .3), "depth": 2.85 - 1.05 * k, "hop": max(-.12, .25 + .20 * math.sin(k * math.pi) - .37 * k * k), "lean": .20 * math.sin(k * math.pi) * (1 if name != "attitude" else -1), "squash": .90 if i == 6 else 1.03 if i > 2 else 1, "looky": .6, **oh}))
    floor = lambda i: seat(**{**arm("l", 1.1 + .15 * wave(i, 5), .2, .3), **arm("r", 1.1 - .15 * wave(i, 5), .2, .3), "depth": 1.80, "hop": -.12, "lookx": 1.1 * wave(i, 5), "looky": .8 * math.cos(i * math.tau / 5), "roll": .12 * wave(i, 5), "lean": .02 * wave(i, 5), **oh})
    yield "falls", 1, fall, [floor(i) for i in range(5)], []
    yield "rises", 2, [], [{**between({**own, **floor(0)}, {**own, **stood}, k), **CHAIR, "hop": -.12 * (1 - k) + .05 * math.sin(k * math.pi)} for k in (.35, .75)], []
    points = [] # in the menu it points at what the finger is on: to all sides, two steps from one to the next
    for i in range(18):
        a = i / 18 * math.tau; x, y = math.sin(a), math.cos(a); side = "r" if x >= 0 else "l"; high = math.acos(max(-1, min(1, -y))); near = min(1, abs(x) * 2.2) # high 0: straight down
        up = .42 + ((min(2.6, max(.55, high)) if y < .8 else 2.5) - .42) * near
        points.append(like(**arm(side, up, .1 + .25 * (high > 1.8), .10 + .35 * (1 - near)), yaw=-.42 * x, pitch=.17 * y, roll=.06 * x, lookx=.6 * x, looky=.6 * y, glow=.8, awake=1) | SMALL)
    yield "points", 1, [], points, []
    yield "small", 0, [], [rest(0) | SMALL], shut
def make(name="cauta", passes=28):
    clip, rows = [], []
    for title, kind, into, loop, beside in clips(name):
        clip.append((title, len(rows), len(into), len(loop), kind, len(beside))); rows += into + loop + [dict(p, **b) for p in loop for b in beside]
    mids = {c[0]: c for c in clip}; middle = mids["rest"][1] + LEVELS // 2
    all_ = render([numbers(name, **{**VIEW, **p}) for p in rows], S, passes)[..., :3]
    points = ((all_[..., 0].astype(np.uint16) + 4).clip(0, 255) >> 3 << 11) | ((all_[..., 1].astype(np.uint16) + 2).clip(0, 255) >> 2 << 5) | ((all_[..., 2].astype(np.uint16) + 4).clip(0, 255) >> 3); points[all_.max(-1) < 7] = 0
    # 255 colours that lie near all of it, weighed by how often they are there
    used, many = np.unique(points[::3], return_counts=True); keep = used != 0; used, many = used[keep], many[keep].astype(float) ** .6
    rgb = lambda p: np.stack([(p >> 11) * 8.2 * .8, (p >> 5 & 63) * 4.05 * 1.1, (p & 31) * 8.2 * .7], -1).astype(np.float32); at = rgb(used); rng = np.random.default_rng(1)
    mid = at[rng.choice(len(at), COLOURS, False, many / many.sum())]
    for _ in range(40):
        near = ((at[:, None] - mid[None]) ** 2).sum(-1).argmin(1); weight = np.bincount(near, many, COLOURS); new = np.stack([np.bincount(near, many * at[:, k], COLOURS) for k in range(3)], -1) / np.maximum(weight, 1e-9)[:, None]; mid = np.where(weight[:, None] > 0, new, at[rng.integers(len(at), size=COLOURS)])
    near = ((at[:, None] - mid[None]) ** 2).sum(-1).argmin(1); off = np.sqrt(((at - mid[near]) ** 2).sum(-1)); r, g, b = mid[:, 0] / .8 / 8.2, mid[:, 1] / 1.1 / 4.05, mid[:, 2] / .7 / 8.2
    colours = np.concatenate([[0], (np.rint(r).astype(int).clip(0, 31) << 11 | np.rint(g).astype(int).clip(0, 63) << 5 | np.rint(b).astype(int).clip(0, 31))]).astype(np.uint16)
    table = np.zeros(65536, np.uint8); table[used] = near + 1; rest_ = np.setdiff1d(np.unique(points), used); rest_ = rest_[rest_ != 0]
    if len(rest_): table[rest_] = ((rgb(rest_)[:, None] - mid[None]) ** 2).sum(-1).argmin(1) + 1
    index = table[points]
    base = {}
    seated = mids["sits"][1] + mids["sits"][2] # the same for all that sit
    for title, first, into, loop, kind, beside in clip: # what may lie below each
        for i in range(into + loop): base[first + i] = [middle] if title not in ("points", "small", "sits", "sleeps", "falls", "rises") and first + i != middle else [seated] if title in ("sits", "sleeps", "falls", "rises") and first + i != seated else []
        for i in range(loop * beside): base[first + into + loop + i] = [first + into + i // beside]
    def spans(a, under=None):
        out = []
        for y in range(S):
            is_ = np.flatnonzero(a[y] if under is None else a[y] != under[y]); out.append((0, 0) if not len(is_) else (int(is_[0]), int(is_[-1] - is_[0] + 1)))
        return out
    heads, body, chosen, rowsAt = {}, bytearray(), {}, bytearray()
    for k in [middle, seated] + [k for k in range(len(rows)) if k not in (middle, seated)]:
        full = spans(index[k]); best, under = full, -1
        for b in base[k]:
            alike = np.abs(all_[k].astype(np.int16) - all_[b]).max(-1) < 11; mine = np.where(alike, index[b], index[k]); s = spans(mine, index[b])
            if chosen[b] == -1 and (sum(n for _, n in s) < .8 * sum(n for _, n in full) ): best, under, made = s, b, mine
            elif chosen[b] != -1 and sum(n for _, n in s) < .5 * sum(n for _, n in full): best, under, made = s, b, mine
        chosen[k] = under; index[k] = made if under >= 0 else index[k]; ys = [y for y, (_, n) in enumerate(best) if n]; y0, y1 = (min(ys), max(ys) + 1) if ys else (0, 0)
        left = min((x for x, n in best if n), default=0); right = max((x + n for x, n in best if n), default=0)
        heads[k] = (y0, y1 - y0, under, left, right, len(rowsAt))
        for y in range(y0, y1): x, n = best[y]; rowsAt += struct.pack("<HHI", x, n, len(body)); body += index[k][y, x:x + n].tobytes()
    heads = [heads[k] for k in range(len(rows))]; head = 12 + 512 + 12 * len(clip) + 20 * len(rows); out = bytearray()
    for title, first, into, loop, kind, beside in clip: out += struct.pack("<6H", first, into, loop, kind, beside, 0)
    for y0, n, under, left, right, at_ in heads: out += struct.pack("<6hII", y0, n, under, left, right, 0, head + at_, 0)
    colour = colours.byteswap().tobytes().ljust(512, b"\0"); start = head + len(rowsAt); packed = bytearray(rowsAt)
    for i in range(0, len(packed), 8): struct.pack_into("<I", packed, i + 4, start + struct.unpack_from("<I", packed, i + 4)[0])
    data = colour + bytes(out) + bytes(packed) + bytes(body); file = b"FIG2" + struct.pack("<IHH", zlib.crc32(data), len(clip), len(rows)) + data; (BUILD / f"{name}.fig").write_bytes(file)
    big = [i for i, c in enumerate(clip) if c[0] not in ("points", "small")]; ext = lambda f: (min(f(h) for h in heads[:clip[-2][1]] if h[1]))
    print(f"{name}: {len(rows)} pictures, {len(file) / 1e6:.2f} MB ({len(zlib.compress(file, 9)) / 1e6:.2f} packed), colours off by {np.average(off, weights=many):.1f} of 255; rows {ext(lambda h: h[0])} to {-ext(lambda h: -h[0] - h[1])}, columns {ext(lambda h: h[3])} to {-ext(lambda h: -h[4])}")
    return index, colours, clip, file
def sheet(index, colours, clip, name, step=1):
    from PIL import Image, ImageDraw; v = colours[index]; pic = lambda k: Image.fromarray(np.stack([(v[k] >> 11) * 255 // 31, (v[k] >> 5 & 63) * 255 // 63, (v[k] & 31) * 255 // 31], -1).astype(np.uint8)).crop((58, 50, 408, 400)).resize((116, 116), 3)
    most = max(c[2] + c[3] for c in clip); s = Image.new("RGB", (most * 116 + 60, len(clip) * 116), (30, 30, 30)); d = ImageDraw.Draw(s)
    for j, c in enumerate(clip): d.text((2, j * 116 + 50), c[0]); [s.paste(pic(c[1] + i), (60 + i * 116, j * 116)) for i in range(c[2] + c[3])]
    s.save(BUILD / f"movements-{name}.png")
FACE = 92 # points of a small portrait
def album():
    """build/figures.all, which flash.sh writes beside the program. "FIGS", a check over all that follows (4 bytes), how many, how wide a portrait is (u16);
    for each: where, packed size, whole size, check of the whole (u32); the portraits (16 bits a point, as the glass wants them); and each figure packed as zlib does it."""
    files = [(BUILD / f"{n}.fig").read_bytes() for n in WHO]; packed = [zlib.compress(f, 9) for f in files]
    a = render([numbers(n, **{**STANDS.get(n, {}), "yaw": 0, "roll": 0, "span": 1.62, "cy": .36, "arml": .1, "armr": .1, "elbowl": 0, "elbowr": 0, "fwdl": 0, "fwdr": 0}) for n in WHO], FACE * 3, 24)[..., :3].reshape(len(WHO), FACE, 3, FACE, 3, 3).mean((2, 4)).round().astype(np.uint16)
    faces = ((a[..., 0] >> 3 << 11) | (a[..., 1] >> 2 << 5) | (a[..., 2] >> 3)).astype(np.uint16).byteswap().tobytes(); at = 12 + 16 * len(files) + len(faces); at += -at % 4; heads = b""
    first = at
    for f, z in zip(files, packed): heads += struct.pack("<4I", at, len(z), len(f), zlib.crc32(f)); at += len(z) + (-len(z) % 4)
    rest_ = struct.pack("<HH", len(files), FACE) + heads + faces; rest_ += bytes(first - 8 - len(rest_)) + b"".join(z + bytes(-len(z) % 4) for z in packed)
    out = b"FIGS" + struct.pack("<I", zlib.crc32(rest_)) + rest_; (BUILD / "figures.all").write_bytes(out); print(f"all: {len(out) / 1e6:.2f} MB; the largest needs {max(map(len, files)) / 1e6:.2f} MB of memory")
    assert len(out) <= 0xCE0000 and max(map(len, files)) <= 4300000, "too large for the pendant"
if __name__ == "__main__": # one figure, or all of them, a few at a time
    if sys.argv[1:] == ["album"]: album()
    elif sys.argv[1:]:
        for name in sys.argv[1:]: *one, _ = make(name); sheet(*one, name)
    else:
        import subprocess
        for some in (list(WHO)[i:i + 4] for i in (0, 4)):
            jobs = [subprocess.Popen([sys.executable, __file__, n]) for n in some]
            if any([j.wait() for j in jobs]): sys.exit(1)
        album()
