# Autonomous Line-Follower Car

**IEEE RAS CUSB, Embedded Systems Committee. Learning Phase graduation project.**
Season October 2026 to September 2027. Prepared by Eyad Mostafa Atwa, Committee's Head.

Each team writes the firmware for an **ATmega32 line-follower car**, wires the
circuit in **Proteus**, and proves the control logic on a **PC track simulator**.
Nothing is built physically: the firmware and the control logic are both checked
in simulation.

The rules, the pin map, the deliverables and the marks all live in the brief:
**[docs/BRIEF.md](docs/BRIEF.md)**. This page is the short version you start from.

**Dates.** Submission on Drive and GitHub is on **Sunday 31 January 2027**.
The presentation and discussion is on **Monday 1 February 2027**.

## Teams and branches

| Team | Vice Head | Initials | Branch |
| --- | --- | --- | --- |
| Team 1 | Mohammed Yasser | MY | `team-1-vh-my` |
| Team 2 | Mariam Samy | MS | `team-2-vh-ms` |
| Team 3 | Saja Abu El Magd | SM | `team-3-vh-sm` |

These are the names the brief uses too, in sections 3.2 and 4.2, so use them
exactly.

If you cloned before Team 2's branch was renamed, your local copy still has the
old name:

```bash
git branch -m team-2-vh-mm team-2-vh-ms
git fetch
git branch -u origin/team-2-vh-ms
```

## Start here

```bash
git clone https://github.com/Eyad-Attwa231/ieee-ras-cusb-embedded-committee-learning-phase-project.git
cd ieee-ras-cusb-embedded-committee-learning-phase-project
git checkout team-1-vh-my
gcc -O2 -Wall -I. test_control.c control.c -o test_control.exe -lm
.\test_control.exe
```

Replace `team-1-vh-my` with your team's branch. The last two commands build and
run the starter tests against the `control.c` you were given. **Not all of them
pass on the first run, and that is on purpose.** Read the next section.

## What is on main, and what your team writes

| File | Comes from | What you do with it |
| --- | --- | --- |
| `control.c`, `control.h` | main | The control logic. What main holds is an indicative example with deliberate mistakes, not a solution. You write the real one. |
| `test_control.c` | main | The starter tests. Same file as Appendix A of the brief, so you do not have to copy it out of a document. Keep every test and add at least three of your own. |
| `sim_hard.c`, `plot_hard.py` | main | The track simulator and its plot script. Read them and run them; you do not change them. |
| `docs/BRIEF.md` | main | The brief. Reference. |
| `docs/path_hard_expected.png` | main | What a correct run on the sample track looks like. Reference, not evidence. |
| `firmware/` | your team | `main.c`, your Microchip Studio project, and the built `.hex`. |
| `proteus/` | your team | `LineFollower.pdsprj`. |
| `evidence/` | your team | Screenshots and your test log. |
| `README.md` | your team | Your team's own page, separate from this one: your members, who did what, your design decisions, your AI usage, and what you have actually built and finished so far. It is part of D7, and it is how the Head and Vice Heads see your progress without reading your code. |

## The control code

### From five sensors to one number

The sensor array gives you one byte per control step. Bit 0 is the leftmost
sensor, bit 4 the rightmost, and a 1 means that sensor sees the line. The car is
centred when the middle sensor is on the line.

Each sensor gets a weight, and the error is the average of the weights of the
sensors that see the line:

The pattern is written the way the brief writes it, PA4 first and PA0 last, so
the last character of `00100` is the leftmost sensor.

| Pattern | Sensors on the line | Weights added | Error | Meaning |
| --- | --- | --- | --- | --- |
| `00100` | middle only | 0 | 0 | centred |
| `01100` | middle and PA3 | 0 + 10 | +5 | line slightly right |
| `01000` | PA3 only | 10 | +10 | line right |
| `10000` | PA4 only | 20 | +20 | line far right |
| `00110` | middle and PA1 | 0 + -10 | -5 | line slightly left |
| `00010` | PA1 only | -10 | -10 | line left |
| `00001` | PA0 only | -20 | -20 | line far left |

So the sign of the error tells you which side the line is on, and its size tells
you how far it is. That single number is what the controller steers by, and it
is also what the tests check first.

### PD: pull back, and stop swinging

The correction is proportional plus derivative:

```c
correction = KP * error + KD * (error - previous_error);
```

- **P** pushes the car back toward the line, harder the further away it is.
- **D** looks at how much the error changed since the last step. When the car is
  swinging back across the line the error is changing fast, so D pulls against
  that change and damps the swing. Without it the car tends to zigzag.
- The loop runs every 10 ms, so "previous error" means the error one step ago.
  A derivative needs a previous value that really is updated every step, and it
  needs to belong to the car's state, not to the whole program.

The correction is then applied to a base speed: the wheel on the outside of the
turn goes faster, the inner wheel slower.

```c
left  = base + correction;
right = base - correction;
```

Slowing down as the error grows (`base = BASE_SPEED - SLOW_K * |error|`, with a
floor of `MIN_SPEED`) buys the car time to turn in a sharp corner.

### Why the outputs are clamped

`left` and `right` are PWM duty values. Timer1 compares them against a counter
that runs 0 to 255, so 0 means "wheel stopped" and 255 means "full speed".
Anything outside that range has no meaning to the timer: a negative duty is not
a reverse, and a duty above 255 is not faster. Clamp both values to 0..255 after
every calculation.

### When no sensor sees the line

Sooner or later the sensor byte is `00000`. Three different things produce it:

- **A gap in the line.** The car is still on the track and the line continues
  after the gap, so the right answer is to keep the last heading for a while.
- **A sharp corner.** The line turned faster than the sensor bar could follow, so
  the car has to turn hard toward the side where the line was last seen.
- **The car has left the track.** No amount of turning will bring the line back.

A good controller decides between these. In practice it remembers which side the
line was last seen on, how long it has been missing, and how far off centre it
was when it disappeared, then either coasts straight, pivots to the remembered
side, or stops. This is the part where an average controller and a good one
differ most, and it is where the Surprise Track will find you out.

### This example is not a solution

`control.c` on main is an indicative example written by the Head: one honest
first attempt at the whole loop, with the interface already correct and some of
the logic already right. It contains deliberate mistakes, of the kind you will
write yourself. As it stands, **16 of the 24 starter checks pass and 8 fail**,
and the track simulation derails.

Your job is not to start from a blank file. It is to read this code, find what is
wrong with it, fix it, and be able to explain every change you make. Passing the
starter tests is 2 of the 4 marks for D3; the other 2 are your own tests. When all
24 checks pass, the starter part is done, and that is the point where the real
work on tuning and on the Surprise Track begins.

## Bonus features (optional)

The brief lists five optional bonus features (section 2.3 of
[docs/BRIEF.md](docs/BRIEF.md)). They are extra credit, not part of the minimum. If
your team takes one on, use these pins for it and for nothing else, so that a bonus
build still loads into the same reference circuit. The core pin map does not change.

| Bonus feature | Pin | Part | Notes |
| --- | --- | --- | --- |
| LCD status screen | PB4 to PB7, PC4, PC5 | 16x2 LCD, RS = PB4, E = PB5, D4 = PB6, D5 = PB7, D6 = PC4, D7 = PC5 | 4-bit parallel mode. RW is tied to ground. |
| External I2C EEPROM run log | PB2 (SDA), PB3 (SCL) | 24C32, address 0x50 | Software I2C on PB2 and PB3. |
| Servo steering | PD7 (OC2) | Servo signal wire | Timer2 in PWM mode. |

Why the EEPROM is software I2C: the ATmega32's hardware TWI sits on PC0 and PC1, and
in the fixed pin map those two pins drive the left motor, so the hardware TWI is not
available. The EEPROM driver bit-bangs I2C on PB2 and PB3 instead. This is a constraint
of the fixed pin map, documented here, not a workaround: the pin map stays as it is, and
the bus is driven in software.

## Build, test and simulate

Unit tests on the PC (this is D3):

```bash
gcc -O2 -Wall -I. test_control.c control.c -o test_control.exe -lm
.\test_control.exe
```

Closed-loop track simulation on the sample hard track (this is D6):

```bash
gcc -O2 -Wall -I. sim_hard.c control.c -o sim_hard.exe -lm
.\sim_hard.exe
.venv\Scripts\python.exe plot_hard.py
```

The simulator drives a virtual car around a difficult track using **your**
`control.c` and prints a report: `FINISHED`, `DERAILED` (the line was lost for
more than 1.2 s) or `TIMEOUT / STUCK`. `plot_hard.py` writes `path_hard.png`,
the path your car actually drove. That plot and the printed report are your D6
evidence.

The sample hard track is the only track in this repository. Change
`build_track()` in `sim_hard.c` locally and make your own harder tracks; a
controller tuned for one track is worth very little on the Surprise Track.

### The two tracks are not the same thing

- **The sample hard track** ships with `sim_hard.c`. Every team runs it and
  produces its own output for D6. `docs/path_hard_expected.png` is the plot a
  correct controller produces on this track: a reference for what "it works"
  looks like, **not** something to submit, and not your evidence.
- **The Surprise Track** is a different track that the Head tests your code on
  privately. It is not in this repository, no team has it, and the expected plot
  has nothing to do with it. It rewards staying on the line through sharper
  curves and gaps, and not losing the line at speed. Tune for tracks you have
  never seen.

## Deliverables

The full description of each item is in [docs/BRIEF.md](docs/BRIEF.md), section 3.
Marks are per member: 50, of which 36 are shared with the team and 14 are yours.

| ID | Deliverable | Marks | Where |
| --- | --- | --- | --- |
| D1 | Repository work, your own commits | 6 | individual |
| D2 | Firmware: R1 to R7, a tuned control loop, clean code, pin map | 12 | shared |
| D3 | Unit tests: starter tests plus three of your own | 4 | shared |
| D4, D5 | Proteus project and the test log with screenshots | 6 | shared |
| D6 | Track simulation: FINISHED, report and plot | 4 | shared |
| D7 | Your README | 2 | shared |
| D8 | Presentation: one self-contained HTML file, plus the live demo, your part and questions | 2 + 8 | shared + individual |
| | Surprise Track | 6 | shared |

**The presentation is one interactive HTML file, not slides.** PowerPoint and
Google Slides are not allowed. Each team delivers a single self-contained `.html`
file, opened in a browser, that holds the whole team's slides and the order of the
live demo. It must run offline: no external URLs, no CDN fonts, and no network
requests of any kind, so it cannot break on the venue network. Every member still
presents his own part.

## Rules

- Work only on your team's branch. No pushes to main and none to another team.
- Each team branch has its own `README.md`, separate from this one. It is part of
  D7: keep it up to date with what your team has actually built and finished,
  because it is how the Head and Vice Heads see your progress without reading
  your code.
- The whole toolchain is Windows-only: Microchip Studio and Proteus both run
  only on Windows. A Mac or Linux laptop needs a Windows machine or a lab
  machine.
- Every member commits under his own name. A member with no commits has no work
  to be graded on.
- Commit often, with clear messages. No force pushes. Pull before you push.
- Commit the `.hex`. Do not commit `.exe`, `.elf`, `.csv` or `.venv`: the
  `.gitignore` in the repository already keeps that build output out of git, so
  do not be surprised when your `Debug/` folder and `.exe` files do not appear.
- `control.c` and `control.h` must not include `<avr/io.h>` or touch any AVR
  register, so that the same code builds for the chip and for the PC.
- AI tools are allowed. Write in your README which ones you used and for what,
  and be ready to explain every line you submit.

## Read more

- [docs/BRIEF.md](docs/BRIEF.md): the whole brief, with the pin map, the software
  setup, the Proteus steps, the test checklist and the grading table.
- [docs/path_hard_expected.png](docs/path_hard_expected.png): a correct run on the
  sample hard track.

