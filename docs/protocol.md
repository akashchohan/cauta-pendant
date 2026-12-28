# The line

The pendant and its host send each other lines of text, with sound between them. It is the same by cable and by Bluetooth. [`tools/host.py`](../tools/host.py) is a working host.

## To the pendant: facts

One fact a line: `name words`, ended by a new line. Inside the words `\n` is a new line, `\\` a backslash, and a tab stands between parts. A fact stays until the next one with the same name. Send the clock at least every 10 seconds, because it is also the sign of life.

| Fact | Parts | Shows |
| --- | --- | --- |
| `clock` | seconds since 1970, tab, minutes from UTC | Time and date |
| `mood` | `rest`, `listening`, `thinking`, `answering`, `speaking`, `done` | What the ring and the face do |
| `heard` | words | What you said, while you say it |
| `doing` | words | What it works on, below your question |
| `answer` | words | The answer. Lines that begin with `- ` become points |
| `saying` | words | The sentence that begins to sound now. It stands on the board before the figure |
| `note` | words, or nothing | A message on top of everything. A tap sends `seen` |
| `later` | number, or nothing | Comes before `note`: this message is the reminder with that number. It stays until it was seen, and can be put off |
| `ask` | id, tab, question, tab, more about it | Yes and no |
| `weather` | degrees, tab, words | Today |
| `today` | lines of time, tab, words, tab, number | Today. A line with a number can be opened, moved and done. A time without a day (`18:00`) is of today: when the host is away, the pendant rings then by itself |
| `ideas` | lines of words | The first one can be tapped on the page Today, and comes back as `say` |
| `light` | on (1 or 0), tab, percent, tab, name, tab, `#colour` | Light, all lamps together |
| `lamps` | lines of name, tab, on, tab, percent, tab, `#colour` | Each lamp |
| `music` | plays (1 or 0), tab, title, tab, artist | Music |
| `chats`, `chat` | see `case CLAUDE` in `face.h` | The page Claude |
| `texts` | `ok`, `away` or `link`, then for each chat a line: id, tab, name, tab, last words, tab, time, tab, unread, tab, group (1 or 0) | The list on the page Messages. Send it only after `text list` |
| `text` | id, tab, name, tab, group, then for each message a line: mine (1 or 0), tab, who, tab, time, tab, words | The open chat. Another id than the open one is ignored. A time is shown where it differs from the one before |
| `unread` | number | The small point beside the icon, and the line below the figure |
| `quick` | lines of words | Ready answers. A tap puts one into the keyboard's field, it does not send it |
| `arrived` | id, tab, name, tab, a number that grows | Somebody has written just now |
| `typed` | words | Spoken words for the keyboard |
| `finds` | number, kind (`places`, `thing`, `song`, `map`, `way`, `none`), words above (of places and things: the name of the list), words below, number of the map, what opens (`list`, or the number of a card from 1 on), a number that is new whenever it is to open, how one can go there (of a way: `*walk 17 min;car 5 min`, the star is the one on the map, no time: not known yet); then for each card a line, at most 8: title, about, rating, how many rated, who says so, how far, open or closed, its sign (`food`, `cup`, `pin`). Tabs between all of them | What was asked for. A new number opens the page Maps by itself, the voice goes on. With `none` the words above are a problem to show |
| `guide` | directions that run: the name of the place, then a line for each step (at most 40): its sign (`ahead`, `left`, `right`, `slight-left`, `sharp-right`, `back`, `round`, `there` ...) and what to do. Empty: they are over |
| `going` | where its owner is on that way: `on`, `near` (it shakes), `lost`, `blind` (nobody knows the place: the arrow turns grey and stays where it was last) or `there`; the number of the next step from 0 on; how far to it; what is left; where its owner stands on the newest map and on the one before, as `number x y degrees`, counted from the middle of the map, with a semicolon between them |
| `chart` | a map: its number, a tab, where it comes from as `map x y larger nearer` (the map its owner moved, what lay at x, y there and lies in the middle now, how much larger, and the wish it answers; `0 0 0 1 0`: from nowhere), then for each street name on it a tab and `x y name`, counted from the middle. Its picture follows as `pic` 9. It has 656 x 656 points, more than the glass, so a finger moves it at once. The map before stays until this one is unpacked; the pendant writes the names and draws the arrow itself |
| `pic` | number, card, piece, pieces, the piece in base64 | A photo of 466 x 290 points, at most 15 kB, as a plain JPEG. Cards count from 0. 10 more than the card: its small photo for the list, 88 x 88, at most 4.5 kB. Card 9 is the map, sent as 328 x 328 and shown twice as large, at most 18 kB, with the number of the map. Each piece but the last has 900 bytes, and they come in order. `number card 0 0 -`: there is none. The pendant keeps three large photos: card 3 takes the room of card 0 |

`hush` ends the sound that is still waiting.

`pocket 1`, over Bluetooth only: the host sleeps now, but holds the line and wakes for a wish. `pocket 0`: it is awake again. After either the pendant tells at once how it is.

## From the pendant: wishes

Lines that begin with `> `.

| Wish | When |
| --- | --- |
| `talk 1`, `talk 0` | A finger is held down, and lifted. Between them it sends sound. `talk 1 list`, `talk 1 card 2`, `talk 1 way`, `talk 1 map`: this was on the glass, so “it” and “the second one” mean that |
| `talk type` | The same, but the words should come back as `typed` |
| `yes id`, `no id` | The answer to `ask` |
| `seen`, `stop` | A note was read; be quiet |
| `later number 10` | A reminder that has rung: once more in so many minutes |
| `move number 60`, `done number` | One that is still to come: so much later, or done. One that repeats is done only this once |
| `say words` | An idea was tapped: as if they had been spoken |
| `light on`, `light off`, `light 60`, `light colour name` | For all lamps. With a tab and a lamp's name behind it: only for that one |
| `music toggle`, `next`, `previous`, `louder`, `quieter` | |
| `voice on`, `voice off` | Whether it wants to hear answers |
| `wake`, `here` | Only to a host that said `pocket 1`: a finger is on it; it still listens, waits or speaks |
| `claude open id`, `claude say id words`, `claude close` | For the page Claude |
| `text list`, `text open id`, `text close` | What of the page Messages is looked at now. In the dark and behind another page it is `text close`: then nothing counts as read |
| `find map`, `find near food`, `find near coffee` | The page Maps: where its owner is, and what is around |
| `find view 41 120.0 -35.5 1.00`, `find here` | A finger moved map 41: a new one please, with what lies at x, y in its middle, and twice as near for each 1 (-1: half; two fingers send anything in between, such as 0.58). In directions `0 0 1.00` only changes how near the map is, and it still follows its owner; back to where they are |
| `find by car`, `find by walk` | The way that is shown, but by car or on foot |
| `find see 1`, `find way 1`, `find again` | This card is on the glass now, so its photo goes first (`find see 1 1`: it is not here, or not any more); the way there; the same way from where its owner is now |
| `find go`, `find end`, `find tell` | The way that is shown runs now, step by step; it is over; say the last hint once more |
| `find whole`, `find on` | Show the map of the whole way, the directions go on behind it; back to where they are, with a new map |
| `text say id words` | The arrow on the keyboard was tapped: send this |

Every few seconds (to a sleeping host every ten minutes; over Bluetooth in short, so that it fits into one packet) comes a line about itself: `v=1 pendant battery=80 volt=4.01 charging=0 power=1 card=59952 voice=1 link=cable parts=… touches=0 picture=19/13 lost=0 memory=24 rec=0 left=0 quiet=0 manner=cauta`. `card` is free megabytes, `left` files that wait, `manner` the character that was picked (`key` in `souls.h`): the host answers in its way and with its voice.

## Sound

16,000 samples a second, 16 bits, one channel, in pieces of 20 ms (320 samples).

**By cable** a piece is `F5 AF`, 640 bytes of sound (little endian), and one byte that is the sum of the 640. Text never holds `F5`.

**By Bluetooth** it is packed four to one (IMA ADPCM), 165 bytes: number (2), first value (2), step (1), then 160 bytes with two samples each. `Packer` and `Unpacker` in `sound.h` do it.

Send a voice at the speed at which it is spoken. The pendant keeps about six seconds.

## Bluetooth

Service `c4a7b000-6561-7220-8000-436175746121`. Everything needs a paired phone (six digits on the glass).

| Characteristic | Way | What |
| --- | --- | --- |
| `c4a7b001…` | notify | Sound from its microphones |
| `c4a7b002…` | notify | Lines from the pendant |
| `c4a7b003…` | write | Lines to it, in any pieces |
| `c4a7b004…` | write | Sound to it |

It is also a HID mouse and keyboard, but only for a computer that was added on the page Mouse. A phone that takes it for a keyboard would hide its own.

## The recorded day

Send `files`. It answers `> file NAME SIZE` for each, then `> files COUNT`. `part NAME FROM BYTES` brings `> part NAME FROM base64` in several lines. After `kept NAME` a file may go when the card is nearly full; `drop NAME` removes it at once (`> dropped NAME`).

A file is a row of blocks of 165 bytes. A block whose fifth byte is `FF` is a mark, any other is a packet of sound as above. A mark holds: seconds since 1970 (4 bytes), `FF`, milliseconds (2), battery percent or 255 (1), millivolts (2), charging (1), and 1 or 2 where a moment begins or ends (1). A file that breaks off in the middle is still good.

## Orders for trying things

On the cable, lines that begin with `!`.

| Order | |
| --- | --- |
| `!show NAME` | Opens a page; `apps` are the icons |
| `!shake 0` to `3` | The motor: a tick, listening, done, a call |
| `!soul 0` to `8` | Shows another character without keeping it; 8 is the eclipse |
| `!top`, `!top 0`, `1` or `3`, `!top fixed`, `!top auto` | Which side of the board is up: 0 its own top, 1 the USB port, 3 the side across from it; and whether it may find out by itself |
| `!seat` | Is GPIO 17 joined to ground, and where it takes itself to be |
| `!listen`, `!quiet`, `!tone`, `!chime`, `!echo` | Microphones and loudspeaker |
| `!glass`, `!lane`, `!watch`, `!speed` | Screen, radio and the iPhone's music (3: it answers), the fast lane, what pictures cost |
| `!touches`, `!hand`, `!turns` | What the touch chip and the movement chip said lately |
| `!finger x y`, `!two x y x y`, `!up`, `!tilt up right front` | Pretended fingers, pretended position |
| `!mouse`, `!leave`, `!glide x y`, `!roll points ms`, `!clicks size count ms`, `!type words` | The mouse, without a finger |
| `!fall` | If the program ever fell: when, in which task, why and where |
| `!run`, `!unplug`, `!plug` | The last run on the battery; rehearse one |
| `!slumber` | As if nobody had moved or spoken for half an hour: a day that is recorded on the battery pauses 4 seconds later |
| `!life` | What a day without the cable cost: a line for every quarter of an hour, with voltage, percent, and how long it was lit, talked and recorded. The last 24 hours |
| `!nap SECONDS`, `!naps` | Goes dark and naps although the cable is in (30 to 600 seconds; the port is dead meanwhile). Then how long it slept and out of how long, how often, what woke it, and how often phone and computer meet it |
| `!air` | The line to the phone: its speed, what waits, what was lost, how much of a voice came. Without holding anything up, which `!glass` does |
| `!say WORDS` | Asks that, as if a finger had tapped a suggestion |
| `!mic 1`, `!mic 0` | Sound on the cable between them is passed on as if it came from the microphone, which stays closed: to try talking with a computer's voice |
| `!press X Y MS` | A finger lies there on the mouse's page: what it takes hold of, and whether the hand moves the pointer |
| `!room` | Overfills the list of Bluetooth subscriptions for a moment and tells whether every device stayed |
| `!later SECONDS ORDER` | An order that waits. 25 seconds after the last word on the cable it uses Bluetooth, and can be tried that way |
| `!forget` | Forgets every paired phone and computer |
| `!wipe the card` | Only for a card it cannot read: **erases all of it** and makes it FAT32 |
