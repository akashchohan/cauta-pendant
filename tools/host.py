#!/usr/bin/env python3
"""The smallest thing the pendant can talk to. Start here for your own assistant.

    python3 tools/host.py [PORT]     macOS, a USB cable, nothing to install

It gives the pendant the time and a few facts to show. Hold a finger on the glass and speak: your words are saved as a sound
file beside where you started this, and come back through the loudspeaker. Put your own speech recognition and your own
model into answer(). Every word of the line is explained in docs/protocol.md.
"""

import os
import sys
import time
import tty
import wave
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "pendant"))
from try_board import BUSY, MARK, PIECE, find  # noqa: E402

FRAME = len(MARK) + PIECE + 1  # two marks, 20 ms of sound, a check


def answer(sound: bytes) -> str:
    """16,000 samples a second, 16 bits, one channel. Return what the pendant should show."""
    return f"I heard {len(sound) / 32000:.1f} seconds.\nPut your own model into tools/host.py."


def facts() -> dict[str, str]:
    now = time.time()
    return {
        "clock": f"{int(now)}\t{time.localtime(now).tm_gmtoff // 60}",
        "weather": "18\tSunny",
        "today": "18:00\tWater the plants\n19:30\tDinner",
        "ideas": "What can you do?\nTell me something new",
    }


class Pendant:
    def __init__(self, port: str):
        self.line, self.rest = os.open(port, os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK), b""
        tty.setraw(self.line)

    def write(self, data: bytes) -> None:
        while data:
            try:
                data = data[os.write(self.line, data) :]
            except BlockingIOError:
                time.sleep(0.002)

    def tell(self, name: str, words: str) -> None:
        self.write(f"{name} {words}".replace("\\", "\\\\").replace("\n", "\\n").encode() + b"\n")

    def play(self, sound: bytes) -> None:
        """Not faster than it is spoken: the pendant keeps about six seconds."""
        began = time.time()
        for n, at in enumerate(range(0, len(sound) - PIECE + 1, PIECE)):
            piece = sound[at : at + PIECE]
            self.write(MARK + piece + bytes([sum(piece) & 255]))
            time.sleep(max(0, began + n * 0.02 - 1 - time.time()))

    def read(self) -> list[str | bytes]:
        """Lines of text, and pieces of sound between them."""
        try:
            self.rest += os.read(self.line, 65536)
        except BlockingIOError:
            time.sleep(0.005)
        found: list[str | bytes] = []
        while self.rest:
            mark, end = self.rest.find(MARK), self.rest.find(b"\n")
            if mark == 0:
                if len(self.rest) < FRAME:
                    break
                sound = self.rest[2 : 2 + PIECE]
                good = sum(sound) & 255 == self.rest[FRAME - 1]
                if good:
                    found.append(sound)
                self.rest = self.rest[FRAME if good else 2 :]
            elif end >= 0 and (mark < 0 or end < mark):
                found.append(self.rest[:end].decode(errors="replace").strip())
                self.rest = self.rest[end + 1 :]
            elif mark > 0:
                self.rest = self.rest[mark:]
            else:
                break
        return found


def main() -> None:
    port = sys.argv[1] if len(sys.argv) > 1 else find()
    if not port:
        sys.exit("No pendant on a cable")
    pendant, told, heard = Pendant(port), 0.0, None
    print(f"Connected to {port}. Hold a finger on the glass and speak. Control and C ends it.", flush=True)
    while True:
        BUSY.touch()
        if time.time() - told > 10:  # also the sign of life
            told = time.time()
            for name, words in facts().items():
                pendant.tell(name, words)
        for one in pendant.read():
            if isinstance(one, bytes):
                if heard is not None:
                    heard += one
            elif one.startswith("> "):
                wish = one[2:]
                print(wish, flush=True)
                if wish == "talk 1":
                    heard = b""
                    pendant.tell("mood", "listening")
                elif wish == "talk 0" and heard is not None:
                    pendant.tell("mood", "thinking")
                    name = time.strftime("talk-%H%M%S.wav")
                    with wave.open(name, "wb") as file:
                        file.setnchannels(1), file.setsampwidth(2), file.setframerate(16000)
                        file.writeframes(heard)
                    print(f"saved {name}", flush=True)
                    pendant.tell("mood", "answering")
                    pendant.tell("answer", answer(heard))
                    pendant.tell("mood", "speaking")
                    pendant.play(heard)
                    pendant.tell("mood", "done")
                    heard = None


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        pass
    finally:
        BUSY.unlink(missing_ok=True)
