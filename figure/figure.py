"""Cauta's figure: its eight characters in numbers, and pictures of them. Needs a Mac, numpy and Pillow."""
import pathlib, subprocess, sys, tempfile
import numpy as np
from PIL import Image
HERE = pathlib.Path(__file__).parent; BUILD = HERE.parent / "build"
NAMES = "who breath yaw pitch roll arml armr lidl lidr smile open wide lookx looky hop squash lean fwdl fwdr glow br bg bb sr sg sb ar ag ab browl browr brows eye apart blush headw headh bodyw bodyh pile crooked lidtilt step span cx cy elbowl elbowr sit depth chair kr kg kb".split()
NAMES.remove("step"); NAMES.insert(NAMES.index("lidtilt") + 1, "step"); assert len(NAMES) == 54, len(NAMES)
USUAL = dict(who=0, breath=0, yaw=0, pitch=0, roll=0, arml=.42, armr=.42, lidl=0, lidr=0, smile=.040, open=0, wide=.062, lookx=0, looky=0, hop=0, squash=1, lean=0, fwdl=.10, fwdr=.10, glow=.5,
             browl=0, browr=0, brows=0, eye=.078, apart=.205, blush=.55, headw=.60, headh=.515, bodyw=.425, bodyh=.47, pile=.030, crooked=0, lidtilt=0, step=0, span=2.75, cx=0, cy=0, elbowl=.1, elbowr=.1, sit=0, depth=0, chair=0)
def rgb(text): return [int(text[i:i + 2], 16) / 255 for i in (0, 2, 4)]
WHO = { # base, second, accent, and what differs from the usual one
  "cauta":    ("84AD93", "DDE9DA", "6FAE6A", dict()),
  "romantic": ("D0929B", "F3DAD5", "A92C42", dict(blush=.95, lidl=.14, lidr=.14, lidtilt=-.18, roll=.10, arml=.34, armr=.34, fwdl=.80, fwdr=.80, elbowl=-1.05, elbowr=-1.05, wide=.056)),
  "funny":    ("D3A650", "F5E5C2", "C9543A", dict(open=.080, smile=.012, wide=.084, roll=-.13, arml=2.35, armr=.75, elbowl=.35, elbowr=.5, blush=.6, eye=.082, headw=.61)),
  "strict":   ("4A5A78", "C6CFDC", "8E2F3C", dict(smile=-.004, wide=.048, brows=1, browl=.26, browr=.26, lidl=.24, lidr=.24, lidtilt=-.12, blush=.10, arml=.16, armr=.16, headw=.575, headh=.53, bodyw=.40)),
  "coach":    ("C5744C", "F3DAC6", "2C4F86", dict(open=.058, smile=.018, wide=.074, brows=1, browl=.12, browr=.12, arml=.95, armr=2.2, elbowl=-1.9, elbowr=.55, fwdl=.25, blush=.5)),
  "chill":    ("779DB8", "D9E6EE", "303842", dict(lidl=.47, lidr=.47, smile=.028, wide=.058, crooked=.14, roll=.11, arml=.30, armr=.30, blush=.4, headh=.50, bodyw=.44)),
  "attitude": ("9180B4", "E3DAEE", "B14A7E", dict(lidl=.42, lidr=.28, smile=.022, wide=.050, crooked=.30, brows=1, browl=.10, browr=-.30, yaw=-.22, roll=-.07, arml=.95, armr=.36, elbowl=-1.9, blush=.45)),
  "wise":     ("C4B08E", "F1E8D6", "7A5236", dict(brows=1.35, browl=-.16, browr=-.16, lidl=.14, lidr=.14, smile=.028, wide=.050, eye=.066, blush=.4, bodyw=.45, bodyh=.48, arml=.28, armr=.28, fwdl=.55, fwdr=.55, elbowl=-.7, elbowr=-.7)),
}
CHAIRS = dict(cauta="D8C8AE", romantic="8A3442", funny="3E7480", strict="7A4B30", coach="34507A", chill="CDB792", attitude="C99A3C", wise="4F6E54")
def numbers(name, **more):
    base, second, accent, own = WHO[name]; p = {**USUAL, **own, **more, "who": list(WHO).index(name)}
    p.update(zip(("br", "bg", "bb", "sr", "sg", "sb", "ar", "ag", "ab"), rgb(base) + rgb(second) + rgb(accent))); p.update(zip(("kr", "kg", "kb"), [v * more.get("dim", 1) for v in rgb(CHAIRS[name])])); return [float(p[k]) for k in NAMES]
def render(rows, side=466, passes=24):
    tool = BUILD / "render"; BUILD.mkdir(exist_ok=True); source = HERE / "render.swift"
    if not tool.exists() or tool.stat().st_mtime < source.stat().st_mtime: subprocess.run(["swiftc", "-O", "-o", tool, source], check=True)
    with tempfile.TemporaryDirectory() as d:
        np.array(rows, np.float32).tofile(d + "/in"); r = subprocess.run([tool, d + "/in", d + "/out", str(side), str(passes), HERE / "figure.metal", str(len(NAMES))], capture_output=True, text=True)
        if r.returncode: sys.exit((r.stdout + r.stderr)[:3000])
        return np.fromfile(d + "/out", np.uint8).reshape(-1, side, side, 4)
if __name__ == "__main__":
    all_ = render([numbers(n) for n in WHO], int(sys.argv[1]) if len(sys.argv) > 1 else 466)
    s = all_.shape[1]; sheet = Image.new("RGB", (s * 4, s * 2))
    for i, a in enumerate(all_): sheet.paste(Image.fromarray(a[..., :3]), (i % 4 * s, i // 4 * s))
    sheet.save(BUILD / "figures.png")
