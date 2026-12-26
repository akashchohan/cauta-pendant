#!/bin/bash
# Double-click this on the Mac, then plug the pendant in. It builds the program, puts it on the board and tries every part.
cd "$(dirname "$0")/pendant"
busy=$HOME/Library/Caches/Cauta/ear.busy
trap 'rm -f "$busy"' EXIT
echo; echo "  Cauta's pendant"; echo
echo "  Plug the pendant into this Mac with a USB-C cable that carries data."
echo "  If it was charging without a picture, that is fine too."; echo
port=$(python3 try_board.py wait) || exit 1
echo "  Found a board. If this is NOT the pendant, pull it out now (10 seconds)."; echo
sleep 10
./flash.sh "$port" || { echo; echo "  That did not work. Nothing is broken: hold the BOOT key while you plug it in, then start this again."; read -r -p "  Press Return to close. "; exit 1; }
echo; echo "  The program is on it. Now its parts:"; echo
sleep 4
if python3 try_board.py; then echo; echo "  Everything works."; else echo; echo "  Not everything answered: see the lines that begin with LOOK."; fi
rm -f "$busy"
echo; read -r -p "  Press Return to close. "
