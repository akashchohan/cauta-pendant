"""A short film of how the figure moves: python3 clip.py. Every number runs after its wish like something on a spring."""
import math, subprocess, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFont
from figure import BUILD, NAMES, WHO, numbers, render
from screens import FONT, IVORY, SOFT, S, M, Page, stand, waves, tone, feet
FPS = 30; HOME = dict(span=3.6, cy=.03)
# when, who, what it wishes, words below, and what goes on
PLAY = [(0, "cauta", {}, "I'm here", ""), (1.6, "cauta", dict(yaw=.30, lookx=.6, roll=.05), "I'm here", ""), (2.5, "cauta", dict(armr=2.35, elbowr=.5, roll=-.10, smile=.016, open=.075, wide=.074, lookx=0), "Hello", "waves"),
        (4.3, "cauta", dict(roll=.17, lean=.03, armr=2.45, elbowr=.55, glow=1, lookx=.25, looky=.2, smile=.02, wide=.042), "", "listens"), (6.3, "cauta", dict(yaw=-.16, looky=.7, pitch=-.12, glow=.6, arml=.55, elbowl=-2.0, fwdl=.5), "", "thinks"),
        (7.6, "cauta", dict(glow=.9, arml=.75, armr=.75, elbowl=-.5, elbowr=-.5, fwdl=.5, fwdr=.5, smile=.020, wide=.066), "", "speaks"), (9.8, "cauta", dict(lidl=0, open=.062, wide=.036, smile=-.022), "Whoa!", "shaken"), (11.2, "cauta", {}, "", ""),
        (11.8, "romantic", {}, "Romantic", ""), (13.0, "funny", {}, "Funny", "waves"), (14.2, "strict", {}, "Strict", ""), (15.4, "coach", {}, "Coach", "waves"), (16.6, "chill", {}, "Chill", "music"), (17.8, "attitude", {}, "Attitude", ""), (19.0, "wise", {}, "Wise", ""), (20.4, "cauta", {}, "I'm here", ""), (21.6, None, {}, "", "")]
FREE = ["span", "cx", "cy", "br", "bg", "bb", "sr", "sg", "sb", "ar", "ag", "ab", "who"]
def film():
    at = np.array(numbers("cauta", **HOME)); speed = np.zeros_like(at); rows, about, was = [], [], "cauta"; blink = [1.1, 3.9, 6.9, 9.3, 12.6, 13.7, 16.0, 18.5, 21.0]; sq = 0
    for f in range(int(PLAY[-1][0] * FPS)):
        t = f / FPS; when, who, wish, words, on = [p for p in PLAY if p[0] <= t][-1]; since = t - when
        aim = np.array(numbers(who, **{**HOME, "glow": .25, **wish}))
        if who != was: at[:] = aim; speed[:] = 0; at[NAMES.index("squash")] = .80; at[NAMES.index("hop")] = .0; speed[NAMES.index("roll")] = 2.5; was = who
        fast = 9. if on in ("shaken", "speaks") else 6.5
        for k in range(4): h = 1 / FPS / 4; speed += ((aim - at) * (fast * 2) ** 2 * .35 - speed * fast * 1.15) * h; at += speed * h
        p = dict(zip(NAMES, at)); p["breath"] = math.sin(t * 2.0) * 1.0; p["squash"] += .006 * math.sin(t * 2.0); p["roll"] += .012 * math.sin(t * 1.1); p["arml"] += .025 * math.sin(t * 2 + 1); p["armr"] += .025 * math.sin(t * 2 + .4)
        if on == "waves": side = "arml" if who == "funny" else "armr"; p[side] += .26 * math.sin(since * 11) * min(1, since * 3)
        if on == "speaks": v = max(0, math.sin(since * 19) * .6 + math.sin(since * 11.3) * .5) * min(1, since * 4) * min(1, max(0, 2.1 - since) * 5); p["open"] += .078 * v; p["pitch"] += .03 * math.sin(since * 6); p["arml"] += .16 * math.sin(since * 5); p["armr"] += .16 * math.sin(since * 5 + 2)
        if on == "listens": p["glow"] = .8 + .2 * math.sin(since * 6)
        if on == "music": p["roll"] += .06 * math.sin(since * 9); p["squash"] += .018 * math.sin(since * 18); p["lean"] += .03 * math.sin(since * 9)
        if on == "shaken": e = math.exp(-since * 1.6); p["lean"] += .20 * e * math.sin(since * 26); p["roll"] += .34 * e * math.sin(since * 26 - 1.1); p["arml"] += 1.1 * e; p["armr"] += 1.1 * e; p["lookx"] = 1.0 * e * math.sin(since * 14); p["looky"] = .8 * e * math.cos(since * 14); p["hop"] = .05 * e * abs(math.sin(since * 13))
        for b in blink:
            if 0 <= t - b < .20 and on != "shaken": k = math.sin((t - b) / .20 * math.pi); p["lidl"] = max(p["lidl"], k * 1.02); p["lidr"] = max(p["lidr"], k * 1.02)
        p["lidl"] = max(0, p["lidl"]); p["lidr"] = max(0, p["lidr"]); p["open"] = max(0, p["open"]) if p["open"] > .008 else 0
        p["who"] = round(p["who"]); rows.append([p[n] for n in NAMES]); about.append((who, words, on, since, t))
    size = 540; play = subprocess.Popen(["ffmpeg", "-y", "-loglevel", "error", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", f"{size}x{size}", "-r", str(FPS), "-i", "-", "-c:v", "libx264", "-crf", "17", "-pix_fmt", "yuv420p", "-movflags", "+faststart", BUILD / "new-look.mp4"], stdin=subprocess.PIPE)
    mask = Image.new("L", (S * 3, S * 3)); ImageDraw.Draw(mask).ellipse([0, 0, S * 3 - 1, S * 3 - 1], fill=255); mask = mask.resize((S, S), Image.LANCZOS); small, big = ImageFont.truetype(FONT % "Medium", 20), ImageFont.truetype(FONT % "Medium", 25)
    for first in range(0, len(rows), 60):
        for a, (who, words, on, since, t) in zip(render(rows[first:first + 60], S, 10), about[first:first + 60]):
            im = stand(a, who, feet(3.6, .03)); d = ImageDraw.Draw(im); come = min(1, since * 5); fade = tuple(int(v * come) for v in (SOFT if who == "cauta" else IVORY)); d.text((M, 50), "9:41", IVORY, big, "mm"); d.text((M, 416 + 6 * (1 - come)), words, fade, small, "mm")
            if on in ("listens", "speaks"): p = Page(im); k = min(1, since * 4) * (.55 + .45 * abs(math.sin(since * 5) * math.cos(since * 2.3))); waves(p, 416, tone(who, .35), tone(who), since * 2.4, 19 * k); im = p.im.resize((S, S), Image.LANCZOS)
            page = Image.new("RGB", (size, size), (214, 209, 200)); page.paste(im, ((size - S) // 2,) * 2, mask); play.stdin.write(page.tobytes())
    play.stdin.close(); play.wait(); print(len(rows), "pictures")
if __name__ == "__main__": film()
