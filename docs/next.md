# What comes next, and why

Written on 27 December 2026, from tests of every page, from research, and from what owners of other talking pendants complain about. "Calculated" means nobody has measured it yet.

## What the research says, and what the pendant does with it

| Found | So |
| --- | --- |
| In [ten days with an always-on memory helper](https://arxiv.org/abs/2611.41402), recall and reminders were used most and rated best (ten people of 60 to 86, so take it with care). They wished for a quiet physical control, a clear state, and less talk | One key, a white point while it records, and reminders you can finish or put off with a finger |
| The same study: promises that were picked out of talks by themselves were right only about half the time | Nothing from a recorded day becomes a reminder without a yes |
| Help that [chooses its moment](https://arxiv.org/html/2507.21378v1), or is [silent most of the time](https://arxiv.org/pdf/2505.04066), disturbs less | A reminder rings once, again after one minute and after five, and then waits on the glass |
| People [put off messages](https://www.interruptions.net/literature/Weber-MobileHCI18.pdf) when they can choose until when | "In 10 min" |
| A small screen should be [read in two or three seconds](https://www.nngroup.com/articles/smartwatch-interactions/) | What comes in the next two hours stands below the figure |
| Writing down [the plan of the next days](https://pmc.ncbi.nlm.nih.gov/articles/PMC5758411) let people fall asleep about nine minutes sooner (57 people, one night) | From eight in the evening the page Today offers to plan tomorrow |
| [Short breaks](https://www.ncbi.nlm.nih.gov/pmc/articles/PMC9432722/) leave people less tired; the work itself did not get better | After 25 minutes the timer offers five of rest |
| [Slow breathing](https://link.springer.com/article/10.1007/s12671-023-02294-2), about six breaths a minute, calms for the moment. [Another study](https://pubmed.ncbi.nlm.nih.gov/39864026/) saw a steadier heart rhythm, but no change of mood, and that some people breathe too much | The page Breathe: two minutes, five seconds in, five out. Breathe softly, and stop if you feel dizzy. It is a pause, not a treatment |

## A camera, later

**It cannot be soldered to this board.** A camera needs about a dozen lines and the board has three free ones: 16, 43 and 44.

So it becomes **a small second board with its own chip** that knows one thing: take one picture and hand it over.

| Line | For |
| --- | --- |
| 3.3 V, through a switch | The camera has power only while it takes a picture. [Asleep it would still draw 3 to 4 mA](https://wiki.seeedstudio.com/XIAO_ESP32S3_Consumption/), several times what the sleeping pendant should need |
| Ground | |
| GPIO 16 | Turns that switch on |
| GPIO 43 and 44 | The picture comes as JPEG over a serial line. 640 × 480 points are about 50 KB: a quarter of a second at two million bits a second (calculated) |

A board of the size of a [XIAO ESP32-S3 Sense](https://wiki.seeedstudio.com/xiao_esp32s3_getting_started) (21 × 17.5 mm, 15 mm high with its camera) fits a thicker lid, not today's stone. The case gets a window near the top and **a slide that covers the lens**.

A whole camera board with sound and a plug for a screen, such as [this one with an OV3660](https://docs.waveshare.com/ESP32-S3-CAM-OVxxxx), is 37 × 37 mm. It would be a second layer as wide as the pendant's own board, and its microphones, card slot and charger would all be there twice.

How it should behave:

1. Hold the key and ask "what is this?". The slide must be open. One picture, a sound, a light, and the camera is off again.
2. The pendant hands the picture and the question to Cauta. Cauta answers with its voice.
3. The picture is forgotten after the answer, unless you say "keep it".
4. It never films, and never takes a picture by itself. People nearby [trust a cover they can see](https://arxiv.org/html/2508.07057v1) more than a small light.

**The first step needs no new part:** the wish `look` in the protocol. "Look at this" on the pendant lets the iPhone or a webcam take the picture, and the pendant tells the answer. Everything after the picture is then already built when the small board comes.

## In this order

1. **Forget the last minute.** One press throws away what was just recorded. Those who wore other recorders asked for it.
2. **Promises of the day.** In the evening Cauta shows what it believes you promised, one at a time: yes or no.
3. **Reminders at an event**, not only at a time: "when I am at my desk" (it knows its dock), "when I am home".
4. **`look`** with the camera of the iPhone.
5. **New versions through the air**, signed, only on the dock and only after a yes. Until then an update needs the cable.
6. **Where is my iPhone?** It rings when you ask the pendant.
7. **The small camera board**, when 4 is used every week. If it is not, no camera is needed.
