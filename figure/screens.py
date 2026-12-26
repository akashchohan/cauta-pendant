"""The new screens as pictures, before any of it is built for the pendant: python3 screens.py"""
import math, os
from PIL import Image, ImageDraw, ImageFont, ImageFilter
from figure import BUILD, WHO, numbers, render
S = 466; K = 3; M = S / 2
FONT = os.environ.get("MONTSERRAT") or "/Library/Frameworks/R.framework/Versions/4.5-arm64/Resources/library/grDevices/fonts/Montserrat/static/Montserrat-%s.ttf"
IVORY, SOFT, DISC = (243, 238, 228), (140, 134, 124), (27, 26, 24)
def hexed(t): return tuple(int(t[i:i + 2], 16) for i in (0, 2, 4))
def tone(who, up=0): c = hexed(WHO[who][0]); return tuple(int(v + (255 - v) * up) for v in c)
class Page:
    def __init__(self, back=None): self.im = (back or Image.new("RGB", (S, S))).resize((S * K, S * K), 3); self.d = ImageDraw.Draw(self.im)
    def text(self, x, y, t, size, c=IVORY, bold="Medium", anchor="mm", gap=0):
        f = ImageFont.truetype(FONT % bold, int(size * K))
        self.d.text((x * K, y * K), t, c, f, anchor)
    def disc(self, x, y, r, c): self.d.ellipse([(x - r) * K, (y - r) * K, (x + r) * K, (y + r) * K], c)
    def line(self, pts, w, c, closed=False):
        pts = [(x * K, y * K) for x, y in pts] + ([(pts[0][0] * K, pts[0][1] * K)] if closed else []); r = w * K / 2
        for (a, b), (e, f) in zip(pts, pts[1:]):
            n = max(1, int(math.hypot(e - a, f - b) / (r * .25)))
            for i in range(n + 1): x, y = a + (e - a) * i / n, b + (f - b) * i / n; self.d.ellipse([x - r, y - r, x + r, y + r], c)
    def arc(self, x, y, r, a, b, w, c): n = max(8, int(abs(b - a) / 2)); self.line([(x + r * math.sin(math.radians(a + (b - a) * i / n)), y - r * math.cos(math.radians(a + (b - a) * i / n))) for i in range(n + 1)], w, c)
    def pill(self, x, y, w, h, c): self.d.rounded_rectangle([(x - w / 2) * K, (y - h / 2) * K, (x + w / 2) * K, (y + h / 2) * K], h / 2 * K, c)
    def done(self):
        a = self.im.resize((S, S), Image.LANCZOS); m = Image.new("L", (S * K, S * K)); ImageDraw.Draw(m).ellipse([0, 0, S * K - 1, S * K - 1], fill=255); return Image.composite(a, Image.new("RGB", (S, S)), m.resize((S, S), Image.LANCZOS))
def icon(p, name, x, y, c, s=1, w=2.6):  # thin, round, one weight, drawn in a box of 40
    P = lambda *a: [(x + a[i] * s, y + a[i + 1] * s) for i in range(0, len(a), 2)]; line = lambda *a, closed=False: p.line(P(*a), w, c, closed); arc = lambda cx, cy, r, a, b: p.arc(x + cx * s, y + cy * s, r * s, a, b, w, c); dot = lambda cx, cy, r: p.disc(x + cx * s, y + cy * s, r * s, c)
    if name == "Mouse": line(-8, -12, -8, 9, -3, 4.5, 1, 12, 4.5, 10.4, .8, 3, 7.5, 2.4, closed=True)
    if name == "Claude": arc(0, -1, 13, -150, 150); line(-6.5, 10.3, -9.5, 15, -1, 12.2, 6.5, 10.3); [dot(i * 5.4, -1, 1.7) for i in (-1, 0, 1)]
    if name == "Today": line(-12, -9, -9.5, -11.5, 9.5, -11.5, 12, -9, 12, 9.5, 9.5, 12, -9.5, 12, -12, 9.5, closed=True); line(-12, -4, 12, -4); line(-6, -15, -6, -11); line(6, -15, 6, -11); dot(5.5, 5.5, 2)
    if name == "Music": line(-5, 9, -5, -10, 10, -13, 10, 6); arc(-8.6, 9, 3.6, 0, 360); arc(6.4, 6, 3.6, 0, 360)
    if name == "Light": arc(0, -4, 10, -142, 142); line(-6.1, 4, -4.2, 9.5, 4.2, 9.5, 6.1, 4); line(-3, 14, 3, 14)
    if name == "Timer": arc(0, 2, 12, 0, 360); line(0, 2, 0, -5); line(-3.5, -14.5, 3.5, -14.5)
    if name == "Record": arc(0, 0, 13, 0, 360); dot(0, 0, 5.5)
    if name == "Settings":
        for yy, k in ((-8, 5), (0, -5), (8, 3)): line(-13, yy, k - 4.6, yy); line(k + 4.6, yy, 13, yy); arc(k, yy, 3.4, 0, 360)
    if name == "Mood": arc(0, 0, 13, 0, 360); dot(-4.6, -3, 1.8); dot(4.6, -3, 1.8); arc(0, 0, 6.5, 125, 235)
    if name == "play": p.d.polygon([(a * K, b * K) for a, b in P(-7, -11, 12, 0, -7, 11)], c); line(-7, -11, 12, 0, -7, 11, closed=True)
    if name == "pause": p.line(P(-5.5, -10, -5.5, 10), 5.5 * s, c); p.line(P(5.5, -10, 5.5, 10), 5.5 * s, c)
    if name in ("next", "back"): k = 1 if name == "next" else -1; line(-7 * k, -8, 4 * k, 0, -7 * k, 8); line(8 * k, -8, 8 * k, 8)
    if name == "x": line(-7, -7, 7, 7); line(7, -7, -7, 7)
def ground(im, rgb, y, wide, much=.20):  # a breath of its own colour under its feet
    g = Image.new("L", (S, S)); d = ImageDraw.Draw(g); d.ellipse([M - wide, y - 7, M + wide, y + 9], fill=int(255 * much)); g = g.filter(ImageFilter.GaussianBlur(9)); return Image.composite(Image.new("RGB", (S, S), rgb), im, g)
def stand(a, who, feet=None, wide=70):  # the figure on black, with the ground under it
    im = Image.fromarray(a); black = Image.new("RGB", (S, S)); black = ground(black, tone(who), feet, wide) if feet else black
    r, g, b, al = im.split(); up = Image.merge("RGB", (r, g, b)); import numpy as np
    x = np.asarray(up, float) + np.asarray(black, float) * (1 - np.asarray(al, float)[..., None] / 255); return Image.fromarray(x.clip(0, 255).astype("uint8"))
def feet(span, cy): return M + (1.10 + cy) * S / span
def waves(p, y, c, second, t=0, tall=17, half=96):
    for n, (many, k, col) in enumerate(((5.2, .5, tuple(v // 3 for v in second)), (10.5, .65, tuple(int(v * .6) for v in second)), (7.5, 1, c))):
        p.line([(M + u * half, y + tall * k * (1 - u * u) ** 2 * math.sin(u * many + n * 2 + t * (4 + n))) for u in [i / 48 - 1 for i in range(97)]], 2.6 if n == 2 else 1.8, col)
APPS = ["Mood", "Claude", "Today", "Music", "Light", "Timer", "Record", "Mouse", "Settings"]
def make():
    home, menu = dict(span=3.6, cy=.03), dict(span=6.0, cy=-.20)
    rows = [numbers("cauta", **home, glow=.25), numbers("chill", **menu, yaw=.34, pitch=.16, roll=.08, lidl=.3, lidr=.3, lookx=.5, looky=-.6, armr=.98, elbowr=.05),
            numbers("cauta", **home, roll=.17, lean=.03, armr=2.45, elbowr=.55, glow=1, lookx=.25, looky=.2, smile=.02, wide=.04), numbers("coach", span=2.75, cy=.30, open=.075, glow=.8, arml=.95, armr=1.7, elbowr=.9),
            numbers("romantic", span=2.9, cy=.12), numbers("funny", span=2.9, cy=.12), numbers("attitude", span=2.9, cy=.12)]
    a = render(rows, S, 48); out = []
    p = Page(stand(a[0], "cauta", feet(3.6, .03))); p.text(M, 50, "9:41", 25, IVORY); p.text(M, 416, "I'm here", 20, SOFT); out.append(("Home", p))
    p = Page(stand(a[1], "chill", feet(6.0, -.20), 44))
    for i, n in enumerate(APPS):
        w = 2 * math.pi * i / len(APPS); x, y = M + 176 * math.sin(w), M - 176 * math.cos(w); on = n == "Light"
        if on: p.disc(x, y, 39, tone("chill", .12))
        icon(p, n, x, y, (18, 20, 22) if on else IVORY, 1.12, 2.7)
    p.text(M, 322, "Light", 24, IVORY); out.append(("Menu", p))
    p = Page(stand(a[2], "cauta", feet(3.6, .03))); waves(p, 414, tone("cauta", .35), tone("cauta"), 1.1); out.append(("It listens", p))
    p = Page(stand(a[3], "coach")); im = p.im.load(); shade = Image.new("L", (1, S)); [shade.putpixel((0, y), int(255 * min(1, max(0, (y - 262) / 66)))) for y in range(S)]
    p.im.paste((0, 0, 0), (0, 0), shade.resize((S * K, S * K))); waves(p, 418, tone("coach", .35), tone("coach"), 2.2, 15); p.text(M, 346, "Ten minutes. Shoes on,", 22); p.text(M, 376, "we go outside.", 22); out.append(("It speaks", p))
    p = Page(stand(a[4], "romantic"))
    for who, k, side in (("funny", 5, 1), ("attitude", 6, -1)): # its neighbours look in from the sides
        b = stand(a[k], who).resize((S * 2, S * 2), 3).resize((250, 250), Image.LANCZOS).point(lambda v: int(v * .30)); q = Image.new("RGB", (S, S)); q.paste(b, (int(M + side * 196 - 125), 100)); q = q.resize((S * K, S * K), 3); from PIL import ImageChops; p.im = ImageChops.lighter(p.im, q); p.d = ImageDraw.Draw(p.im)
    shade = Image.new("L", (1, S)); [shade.putpixel((0, y), int(255 * min(1, max(0, (y - 318) / 60)))) for y in range(S)]; p.im.paste((0, 0, 0), (0, 0), shade.resize((S * K, S * K)))
    p.text(M, 378, "Romantic", 30); [p.disc(M + (i - 3.5) * 14, 414, 3.4 if i == 1 else 2.3, tone("romantic", .2) if i == 1 else (80, 76, 70)) for i in range(8)]; out.append(("Mood", p))
    p = Page(); warm = (242, 190, 118); p.arc(M, M, 205, -135, 135, 9, (34, 32, 29)); p.arc(M, M, 205, -135, -135 + 270 * .62, 9, warm); e = math.radians(-135 + 270 * .62); p.disc(M + 205 * math.sin(e), M - 205 * math.cos(e), 13, IVORY)
    p.text(M, 116, "Bedroom", 21, SOFT); p.text(M, 206, "62", 96, IVORY); [p.disc(M + (i - 2) * 58, 310, 21 if i != 1 else 23, c) for i, c in enumerate(((250, 236, 214), warm, (228, 120, 104), (120, 160, 226), (128, 196, 150)))]; p.arc(M - 58, 310, 29, 0, 360, 2.4, IVORY); icon(p, "Light", M, 392, IVORY, 1.1); out.append(("Light", p))
    p = Page(); c = tone("wise", .15)
    for i in range(60): w = i * 6; on = i <= 12; r0 = 186 if i % 5 else 178; p.line([(M + r * math.sin(math.radians(w)), M - r * math.cos(math.radians(w))) for r in (r0, 206)], 3 if i % 5 else 4.4, c if on else (52, 49, 45))
    p.disc(M + 196 * math.sin(math.radians(72)), M - 196 * math.cos(math.radians(72)), 17, IVORY); p.text(M, 210, "12:00", 78); p.pill(M, 314, 148, 58, IVORY); p.text(M, 314, "Start", 23, (20, 19, 17)); out.append(("Timer", p))
    p = Page(); p.text(M, 128, "Clair de lune", 31); p.text(M, 166, "Claude Debussy", 20, SOFT); p.disc(M, 256, 46, IVORY); icon(p, "pause", M, 256, (20, 19, 17), 1.25); icon(p, "back", M - 112, 256, IVORY, 1.35, 3); icon(p, "next", M + 112, 256, IVORY, 1.35, 3); p.line([(M - 92, 352), (M + 92, 352)], 4, (46, 44, 40)); p.line([(M - 92, 352), (M - 18, 352)], 4, tone("cauta", .2)); p.disc(M - 18, 352, 8, IVORY); out.append(("Music", p))
    g = 34; W = (S + g) * 4 + g; H = (S + 78) * 2 + g; sheet = Image.new("RGB", (W, H), (214, 209, 200)); d = ImageDraw.Draw(sheet)
    for i, (name, p) in enumerate(out):
        x, y = g + i % 4 * (S + g), g + i // 4 * (S + 78); im = p.done(); m = Image.new("L", (S * 2, S * 2)); ImageDraw.Draw(m).ellipse([0, 0, S * 2 - 1, S * 2 - 1], fill=255); sheet.paste(im, (x, y), m.resize((S, S), Image.LANCZOS)); d.text((x + M, y + S + 24), name, (60, 56, 50), ImageFont.truetype(FONT % "Medium", 24), "mm")
        im.save(BUILD / f"new-{i}.png")
    sheet.save(BUILD / "new-screens.png")
if __name__ == "__main__": make()
