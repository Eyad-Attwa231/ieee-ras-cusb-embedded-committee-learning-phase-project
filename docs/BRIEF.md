# IEEE RAS CUSB, Embedded Systems Committee: Learning Phase Graduation Project

**Autonomous Line-Follower Car**

Season October 2026 to September 2027
Prepared by **Eyad Mostafa Atwa**, Committee's Head

This is the committee's graduation-project brief, kept in the repository as the
authoritative rules document. Every rule, number, pin and mark of the project is
here. The repository front page (`README.md`) is the short version you start
from; if the two ever disagree, this document wins, so tell the Head.

## Contents

- [Teams and branches](#teams-and-branches)
- [1. What Is the Project?](#1-what-is-the-project)
- [2. The Project in Details](#2-the-project-in-details)
  - [2.1 Objectives](#21-objectives)
  - [2.2 System overview](#22-system-overview)
  - [2.3 Required features](#23-required-features)
  - [2.4 Fixed pin map](#24-fixed-pin-map)
  - [2.5 How the control works](#25-how-the-control-works)
  - [2.6 Required software interface](#26-required-software-interface)
  - [2.7 Schedule](#27-schedule)
- [3. Deliverables](#3-deliverables)
- [4. Software You Need](#4-software-you-need)
- [5. How to Simulate Your Work](#5-how-to-simulate-your-work)
- [6. AI Usage and Academic Integrity](#6-ai-usage-and-academic-integrity)
- [7. Grading](#7-grading)
- [Appendix A: Starter test_control.c](#appendix-a-starter-test_controlc)

## Teams and branches

| Team | Vice Head | Initials | Branch |
| --- | --- | --- | --- |
| Team 1 | Mohammed Yasser | MY | `team-1-vh-my` |
| Team 2 | Mariam Samy | MS | `team-2-vh-ms` |
| Team 3 | Saja Abu El Magd | SM | `team-3-vh-sm` |

Use the branch names in the table above exactly. Sections 3.2 and 4.2 of this brief use the same three names:

```bash
git checkout team-1-vh-my
git push origin team-1-vh-my
```

If you cloned before Team 2's branch was renamed, your local copy still has the old name. Fix it once with:

```bash
git branch -m team-2-vh-mm team-2-vh-ms
git fetch
git branch -u origin/team-2-vh-ms
```

## 1. What Is the Project?

The learning-phase graduation project is an **autonomous line-follower car** built around an **ATmega32** microcontroller. Each team designs the firmware, wires the hardware in simulation, and proves that the car follows a line, stops in front of obstacles, and can also be driven manually.

Nothing is built physically. The whole project is verified in simulation in two layers: **Proteus** shows that the firmware and the hardware behave correctly (pins, PWM, serial link), and a **PC track simulator** shows that your control logic really keeps the car on a curved, difficult track.

The project brings together every topic of the learning phase: embedded C and registers, digital I/O, timers and PWM, UART, state machines and testing. It is also your first team project with Git.

## 2. The Project in Details

### 2.1 Objectives

- Apply embedded C on a complete system: registers, Timer1 PWM, UART and digital I/O.
- Keep the control logic separate from the hardware, so that it can be tested on a PC.
- Verify the work in two ways: hardware simulation in Proteus and a closed-loop simulation on a track.
- Work as a team with Git: one branch per team, and every member contributes.
- Present and explain the work like an engineer, not only make it run.

### 2.2 System overview

| Block | In the simulation | Job |
| --- | --- | --- |
| **Controller** | ATmega32 running at 8 MHz | Runs the firmware: reads the sensors, decides, drives the motors. |
| **Line sensors** | Five logic toggles (IR sensor array) | Tell the controller where the line is under the car. |
| **Motor driver** | L293D with two DC motors | Left and right wheels: direction pins plus a PWM enable pin for speed. |
| **Manual link** | UART 9600 baud into a Virtual Terminal | Stands in for the Bluetooth module (HC-05). Receives commands, sends status. |
| **Obstacle input** | A switch on PB1 | Stands in for the ultrasonic sensor: closed means an obstacle is in front. |
| **Mode input** | A switch on PB0 | Selects autonomous or manual mode. |

### 2.3 Required features

Every team must implement all seven features below. They are the minimum for a complete project.

| ID | Feature | What it means |
| --- | --- | --- |
| **R1** | Line following | Read the five sensors, compute the line position, and use PD control (or better) to set the left and right motor speeds. |
| **R2** | Motor control | Timer1 fast PWM for speed, L293D input pins for direction. Forward and reverse both work. |
| **R3** | Obstacle stop | In autonomous mode, both motors stop while the obstacle switch (PB1) is closed. |
| **R4** | Mode switching | PB0 closed = manual mode, PB0 open = autonomous mode. It can be changed at any time. |
| **R5** | Manual control | Over UART: F forward, B backward, L left, R right, S stop, + and - change the speed. Lower case works too. |
| **R6** | Status report | About every 100 ms, print the mode, the obstacle flag, the sensor pattern and the left and right duty values. |
| **R7** | Testable control logic | The control code lives in control.c and control.h with no AVR registers, follows the interface in section 2.6, and has unit tests that run on the PC. |

#### Bonus features (optional)

- LCD status screen showing the mode, speed and obstacle state.
- Run log saved in external I2C EEPROM (speed and number of obstacles avoided), read back after a reset.
- Handling of sharp corners and gaps in the line, and slowing down in corners.
- Full PID with an integral term and anti-windup.
- Servo steering for sharper turns.

### 2.4 Fixed pin map

Use exactly this pin map. It is fixed so that the head can load any team's .hex file into the same reference circuit.

| Signal | ATmega32 pin | Connected to | Notes |
| --- | --- | --- | --- |
| **Line sensors 1 to 5** | PA0 to PA4 | Five logic toggles | 1 = line detected. PA0 is the leftmost sensor, PA4 the rightmost. |
| **Mode switch** | PB0 | Switch to ground | Closed = manual. Use the internal pull-up. |
| **Obstacle switch** | PB1 | Switch to ground | Closed = obstacle. Use the internal pull-up. |
| **Left motor direction** | PC0, PC1 | L293D IN1, IN2 | Forward = PC0 high, PC1 low. |
| **Right motor direction** | PC2, PC3 | L293D IN3, IN4 | Forward = PC2 high, PC3 low. |
| **Left motor speed** | PD5 (OC1A) | L293D ENABLE1 | Timer1 fast PWM, 8-bit. |
| **Right motor speed** | PD4 (OC1B) | L293D ENABLE2 | Timer1 fast PWM, 8-bit. |
| **Serial link** | PD0 (RXD), PD1 (TXD) | Virtual Terminal | 9600 baud, 8 data bits, no parity, 1 stop bit. |

*The microcontroller runs from the internal 8 MHz clock, so `F_CPU` is `8000000UL`.*

#### Bonus pins (optional)

The core pin map above does not change. If your team takes on a bonus feature, use these pins for it and for nothing else, so that a bonus build still loads into the same reference circuit.

| Bonus feature | ATmega32 pin | Connected to | Notes |
| --- | --- | --- | --- |
| **LCD 16x2, 4-bit parallel** | PB4 to PB7, PC4, PC5 | RS = PB4, E = PB5, D4 = PB6, D5 = PB7, D6 = PC4, D7 = PC5 | 4-bit mode. RW is tied to ground. |
| **External I2C EEPROM (24C32)** | PB2 (SDA), PB3 (SCL) | EEPROM at address 0x50 | Software I2C on PB2 and PB3. |
| **Servo steering** | PD7 (OC2) | Servo signal wire | Timer2 in PWM mode. |

Why the EEPROM is software I2C: the ATmega32's hardware TWI sits on PC0 and PC1, and in the fixed pin map those two pins drive the left motor, so the hardware TWI is not available. The EEPROM driver bit-bangs I2C on PB2 and PB3 instead. This is a constraint of the fixed pin map, documented here, not a workaround: the pin map stays as it is, and the bus is driven in software.

### 2.5 How the control works

The five sensors give one byte: bit 0 is the leftmost sensor and bit 4 the rightmost, and a 1 means that sensor sees the line. From this byte you compute a line position (an error):

- Error = 0 when the line is centered, negative when the line is to the left, positive when it is to the right.
- A simple way is to give the sensors weights such as −20, −10, 0, +10, +20 and average the weights of the sensors that see the line.
- Then turn toward the line: left = base + correction and right = base − correction, where correction = Kp * error + Kd * (error − previous error).
- Clamp both outputs to 0..255, because they are PWM duty values.
- Decide what to do when no sensor sees the line (a gap, a corner, or a lost car). This is where good controllers differ from average ones. Whatever you decide, the behaviour must not be the same whether the line was last seen on the left or on the right.

> This is a starting point, not the only answer. Choose your own gains and ideas, and test them. Tuning is part of the project.

### 2.6 Required software interface

The track simulator and the head's tests call your control code through these functions. Keep the names, the types and the meaning of the arguments.

```c
#define NUM_SENSORS 5

typedef struct { /* your own state: previous error, ... */ } ctrl_t;

/* sensors: bit0 = leftmost ... bit4 = rightmost, 1 = line seen.
   returns the line position; *found = 0 when no sensor sees the line */
int8_t line_error(uint8_t sensors, uint8_t *found);

void ctrl_init(ctrl_t *c);

/* called every 10 ms; outputs left/right PWM duty 0..255 */
void ctrl_step(ctrl_t *c, uint8_t sensors, int16_t *left, int16_t *right);
```

control.c and control.h must not use any AVR register or header (no `<avr/io.h>`), so that they compile with both avr-gcc and the PC compiler gcc. Everything that touches hardware stays in main.c.

### 2.7 Schedule

The schedule of the project (deadlines, the evaluation day and the presentation day) is announced by the **Head and Vice Heads**. Follow their announcements.

## 3. Deliverables

### 3.1 What every team must deliver

| # | Deliverable | Details |
| --- | --- | --- |
| **D1** | Git repository work | All work is pushed to your team's branch (rules in section 3.2). Every member has his own commits. |
| **D2** | Firmware | main.c, control.c, control.h, and the built .hex file. It must build without errors and follow the pin map. |
| **D3** | Unit tests | test_control.c, which runs on the PC and passes. Start from the starter file in Appendix A, keep its tests, and add at least three tests of your own. |
| **D4** | Proteus project | The .pdsprj file with the circuit wired as in section 2.4, loading your .hex. |
| **D5** | Simulation evidence | Screenshots of the terminal output, the oscilloscope (PWM) and the manual-mode tests, plus a test log table: input, expected result, observed result. |
| **D6** | Track simulation result | The printed output of the track simulator on the sample track, and the path plot (path_hard.png). |
| **D7** | README.md | Team members and who did what, how to build and run everything, your design decisions, known problems, and which AI tools you used and for what. The `README.md` on your team branch is part of D7: it is your team's own page, separate from the repository's main README, and it describes what your team has actually built and finished so far. It is how the Head and Vice Heads see your progress without reading your code. |
| **D8** | Presentation | Slides prepared by the whole team, plus a live demo (section 3.3). |

### 3.2 Repository and Git rules

The project repository is on GitHub:

https://github.com/Eyad-Attwa231/ieee-ras-cusb-embedded-committee-learning-phase-project

**Each team will have its own branch**, named `team-1-vh-my`, `team-2-vh-ms` and `team-3-vh-sm`, and **every member must push his own work** to the team branch. See [Teams and branches](#teams-and-branches).

**Start here:** on the main branch you will find `control.c` and `control.h`, `test_control.c`, `sim_hard.c` and `plot_hard.py`. Your team branch starts from main, so it already contains them. The `control.c` on main is an indicative example with deliberate mistakes, not a finished solution: your team writes the real one.

- Work only on your team's branch. Do not push to main or to another team's branch.
- Commit often, with clear messages such as "Add PD control and unit tests". One huge commit at the end is not acceptable.
- Each member commits under his own name, so contributions are visible. A member without commits has no work to be graded on.
- No force pushes. Run git pull before you push.
- Do not commit generated files such as .exe, .elf, .csv or the .venv folder. A `.gitignore` in the repository already ignores them, so your build output will not show up in `git status`. The .hex file is the exception: it is not ignored, so commit it.
- Each team branch has its own `README.md`, separate from the repository's main README. Keep it up to date with what your team has actually built and finished so far: it is part of D7, and it is how the Head and Vice Heads see your progress without reading your code.

Use this structure on your branch:

```text
control.c  control.h      from main: you complete them (the control logic)
sim_hard.c  plot_hard.py  from main: the track simulator and its plot script
test_control.c            the starter tests: you keep them and extend them
firmware/                 main.c, the built .hex, your Studio project
proteus/                  LineFollower.pdsprj
evidence/                 screenshots and the test log
README.md                 and the presentation file, in the root
```

Every team branch already has `firmware/`, `proteus/`, `evidence/` and `docs/`, each holding a `.gitkeep`, so the folders are there from your first clone.

**What else is on main:** `docs/` holds two reference files. `docs/BRIEF.md` is this brief in Markdown. `docs/path_hard_expected.png` is the plot a correct controller produces on the sample hard track that ships with `sim_hard.c`: it shows what a correct run looks like, it is a reference and not something to submit, and it is not evidence, because D6 wants the plot that your own run of `plot_hard.py` writes. It is not the Surprise Track either: that is a different track, the Head tests on it privately, and it is not in this repository.

### 3.3 Presentation (whole team)

A presentation is **required from the whole team**. Every member presents his own part and answers questions about it. Cover at least:

- The problem and the system architecture, including the pin map.
- How your control logic works and how you tuned it.
- How you tested it: unit tests, Proteus tests, track simulation.
- A live demo: the Proteus simulation and the track simulation.
- The problems you met, what you learned, and who did what.

**The presentation is one interactive HTML file, not slides.** PowerPoint and Google Slides are not allowed. It has to work in front of the jury, so it must meet these conditions:

- One single self-contained `.html` file per team, opened in a browser.
- It runs offline: no external URLs, no CDN fonts, and no network requests of any kind.
- The whole team's slides and the order of the live demo are in that one file.

The jury can interact with it, and it cannot break on the venue network. Slide count and time per team are announced by the Head and Vice Heads.

## 4. Software You Need

### 4.1 Summary

| Software | Used for | Where to get it |
| --- | --- | --- |
| **Git and a GitHub account** | Pushing your work to the team branch | git-scm.com and github.com |
| **Microchip Studio 7.0** | Writing and building the firmware (.hex) | microchip.com/studio |
| **Proteus (any version)** | Hardware simulation | labcenter.com |
| **GCC for Windows** | Unit tests and the track simulator on the PC | WinLibs (via winget), or MSYS2 |
| **Python 3 and matplotlib** | Plotting the track simulation | python.org |

**The whole toolchain is Windows-only:** Microchip Studio and Proteus both run only on Windows. If your laptop is a Mac or runs Linux, you need a Windows machine or one of the lab machines.

### 4.2 Git and GitHub

1. Create a GitHub account and send your username to the head, so you can be added to the repository.
2. Install Git from git-scm.com with the default options.
3. Open PowerShell and set your identity once:

```bash
git config --global user.name "Your Name"
git config --global user.email "you@example.com"
```

Daily workflow (Team 1 is shown; use your team's branch):

```bash
git clone <repository-link>
cd <repository-name>
git checkout team-1-vh-my
git pull

# ... work, then save and share it:
git add .
git commit -m "Add PD control and unit tests"
git push origin team-1-vh-my
```

### 4.3 Microchip Studio 7.0

Microchip Studio is for Windows only. The current release is 7.0.2594. Download it from the Microchip website; the offline installer (about 1 GB) is the safer choice.

1. Install all pending Windows updates, free at least 6 GB of disk space, and unplug USB boards and programmers.
2. Right-click the installer and choose **Run as administrator**. In the architecture list keep **AVR 8-bit** and uncheck SAM (ARM) to save time and space. Finish, then restart if asked.
3. Create a project: **File → New → Project → GCC C Executable Project**, choose the device **ATmega32**.
4. Add your files: right-click the project → **Add → Existing Item** and choose control.c and control.h from your repository folder. Use the arrow on the Add button and choose **Add as Link**, so Studio uses the same file as the repository. If you copy the files instead, keep both copies identical. Put your own code in main.c.
5. Turn on optimization (needed for `_delay_ms()` to time correctly): right-click the project → **Properties**, set **Configuration** to **All Configurations**, then **Toolchain → AVR/GNU C Compiler → Optimization**, and choose **Optimize for size (-Os)**.
6. Define the clock either with `#define F_CPU 8000000UL` at the top of main.c, or in **AVR/GNU C Compiler → Symbols** as `F_CPU=8000000UL`. Do not do both.
7. Build with **Build → Rebuild Solution**. The output window must end with "Build succeeded" and no warnings about F_CPU or `_delay_ms`.
8. Your hex file is in the project folder, under `Debug\<ProjectName>.hex`.

### 4.4 Proteus

Install **any version of Proteus** from Labcenter Electronics (labcenter.com). The head uses Proteus 9 Professional. The steps in this document are the same for the other versions, apart from small differences in the menus and the window layout.

### 4.5 GCC for the PC

Microchip Studio builds for the chip, not for your laptop, so you need a second compiler for the unit tests and the track simulator.

1. Open PowerShell and run:

```bash
winget install BrechtSanders.WinLibs.POSIX.UCRT
```

2. Close PowerShell and open a new window, so that the PATH is refreshed.
3. Check the install with `gcc --version`. It must print a version number.

If winget cannot find the package, run `winget search winlibs` and use the exact ID it shows, or install MSYS2 from msys2.org instead.

### 4.6 Python and matplotlib

Install Python 3 from python.org and tick **Add python.exe to PATH**. Then create a private environment once in the repository folder, so that no other Python on your laptop can interfere:

```bash
py -3 -m venv .venv
.venv\Scripts\python.exe -m pip install matplotlib
```

Always run the plot script with `.venv\Scripts\python.exe`, not with the plain python command.

## 5. How to Simulate Your Work

Use both layers. Proteus proves that the firmware drives the hardware correctly. The track simulator proves that the control logic keeps the car on the line. Neither one alone is enough.

### 5.1 Layer 1: Proteus

#### Build the circuit

Create a new schematic and press **P** to pick these parts:

| Part | Search name in Proteus | Wiring |
| --- | --- | --- |
| **Microcontroller** | ATMEGA32 | Pins as in the pin map (section 2.4). |
| **H-bridge** | L293D | IN1 to IN4 on PC0 to PC3, ENABLE1 on PD5, ENABLE2 on PD4. Supply both VCC pins and the ground pins. |
| **Two DC motors** | MOTOR | Left on OUT1 and OUT2, right on OUT3 and OUT4. |
| **Five sensor toggles** | LOGICTOGGLE (or LOGIC STATE) | PA0 (leftmost) to PA4 (rightmost). |
| **Two switches** | SWITCH | PB0 and PB1, the other side to ground. No resistors: the firmware enables the pull-ups. |
| **Virtual Terminal** | Virtual Instruments Mode | TXD of the MCU to RXD of the terminal, and RXD to TXD. Set 9600 baud, 8 data bits, no parity, 1 stop bit. |
| **Oscilloscope** | Virtual Instruments Mode | Channel A on PD5, channel B on PD4. |

#### Load the program and run

1. Double-click the ATmega32. For **Program File**, browse to your .hex file.
2. Set **Clock Frequency** to 8MHz and the clock fuses (CKSEL) to the internal 8 MHz option.
3. Press the **Play** button at the bottom left. The terminal window opens and the status lines appear.
4. Click a sensor toggle or a switch while the simulation runs to change its value. Stop the simulation before you edit the circuit, and press Play again after you rebuild the hex.

#### Test checklist

Run every test, take a screenshot, and record the result in your test log (D5).

| Test | Expected result |
| --- | --- |
| **Start-up** | Status lines appear in the terminal about every 100 ms. |
| **Line centered (00100)** | Left and right duty are equal. |
| **Line to the right (01100, 01000, 10000)** | Left duty is larger than right duty, and the difference grows as the line moves to the right. |
| **Line to the left (00110, 00010, 00001)** | The mirror image: right duty larger than left duty. |
| **PWM on the oscilloscope** | The duty cycles on PD5 and PD4 change with the pattern and match the printed values. |
| **Obstacle** | Close PB1 in autonomous mode: both duties go to 0. |
| **Manual mode** | Close PB0. F: both wheels forward. B: both reverse. L and R: one wheel slower. S: stop. + and -: speed changes. |
| **Mode switch** | Opening PB0 returns to autonomous mode at any time. |

### 5.2 Layer 2: unit tests on the PC

Run these from the root of your repository:

```bash
gcc -O2 -Wall -I. test_control.c control.c -o test_control.exe -lm
.\test_control.exe
```

Run the starter tests first on the initialized control.c. Some of them may fail at the beginning: implement your control logic until all of them pass, then add your own tests. The compiler must print no warnings.

A passing run looks like this:

```text
=== test_control ===
test_line_error        ok
test_steering          ok
test_output_limits     ok
test_lost_line         ok
test_init              ok

24 checks, 0 failed
ALL TESTS PASSED
```

### 5.3 Layer 2: closed-loop track simulation

`sim_hard.c` and `plot_hard.py` come from the main branch. The simulator builds a track, drives a virtual car on it using **your** control.c, and reports how it went. Run it from the root of your repository:

```bash
gcc -O2 -Wall -I. sim_hard.c control.c -o sim_hard.exe -lm
.\sim_hard.exe
.venv\Scripts\python.exe plot_hard.py
```

A correct controller prints a report like this one:

```text
progress           : 99 %
max dist to line   : 5.2 cm
steps off track    : 2 (farther than 5 cm)
result             : FINISHED
```

- **FINISHED** means the car reached the end of the track while staying on the line.
- **DERAILED** means the car lost the line for more than 1.2 seconds. **TIMEOUT / STUCK** means it did not get to the end in time.
- The plot shows the track in black, any gap in the line in red, and the path of the car in blue. Put it in your evidence and your slides.

> Do not tune only for the sample track. Change the track in build_track() inside sim_hard.c, make your own harder tracks, and make your controller work on all of them. The Surprise Track will be a track you have not seen.

## 6. AI Usage and Academic Integrity

**Normal AI usage is allowed.** You may use AI tools to explain a concept, find a bug, suggest test cases, or improve your wording.

**There are AI detectors for code.** Your submitted code will be checked with AI detectors. Because of this:

- You must understand every line you submit and be able to explain it. Any member can be asked about any part of the code during the presentation.
- Do not paste a complete solution that you cannot explain. If the detector flags your code, you will be asked to explain it, and an explanation you cannot give counts against you.
- Write in your README which AI tools you used and for what.
- Do not copy code from another team or from the internet without saying so. Following the IEEE code of conduct includes being honest about the origin of your work.

## 7. Grading

Each member is graded out of **50 marks**, so a team of three members is graded out of **150 marks** (3 × 50). The 50 marks of a member have two parts: **shared marks**, which are the same for every member of the team, and **individual marks**, which each member earns by himself.

| Item | Type | Marks | How the marks are earned |
| --- | --- | --- | --- |
| **Firmware (D2)** | Shared | 12 | 3 for line following (R1), 1 each for R2 to R6, 2 for clean code that follows the pin map and builds without warnings, and 2 for a tuned control loop: the gains you chose, why you chose them, and what you tested them on. |
| **Unit tests (D3)** | Shared | 4 | 2 for passing the starter tests, 2 for your own tests (at least three). |
| **Proteus project and evidence (D4, D5)** | Shared | 6 | 3 for a working circuit that follows the pin map, 3 for a complete test log with screenshots. |
| **Track simulation (D6)** | Shared | 4 | 3 for FINISHED on the sample track, 1 for the plot and the printed report. |
| **Surprise Track** | Shared | 6 | How far your car gets and how well it stays on the line on a track that the head tests privately. |
| **README (D7)** | Shared | 2 | Clear, complete and honest, including who did what and the AI usage. |
| **Team slides and demo (D8)** | Shared | 2 | Clear slides and a demo that works. |
| **Repository work (D1)** | Individual | 6 | Your own commits on the team branch: regular, with clear messages, and real work. |
| **Your part and questions (D8)** | Individual | 8 | 5 for presenting your own part clearly, 3 for answering questions about the code and your AI usage. |
| **Total per member** |  | 50 | Shared 36 + individual 14. A team of three: 150. |

- Shared marks are the same for every member of the team. Individual marks differ from member to member, so two members of the same team can end with different totals.
- A member with no commits on the team branch gets 0 for repository work.
- Bonus features (section 2.3) can recover marks lost in the shared part, but a member's total never goes above 50.
- Code that is flagged by the AI detectors and that a member cannot explain loses marks in that member's "Your part and questions", and can reduce the firmware marks.

### The Surprise Track

The head tests your control code privately on a track that is not announced. Do not tune your controller only for the sample track: test it on many different tracks of your own. It rewards staying on the line through sharper curves and gaps, and not losing the line at speed.

*Good luck, and enjoy building it.*

## Appendix A: Starter test_control.c

This is the same file as `test_control.c` in the root of the repository, printed here in full. It checks behaviour that every correct line follower must have, so it does not depend on your gains. Build and run it as in section 5.2. Make all the tests pass, then add at least three tests of your own in the marked place and call them from main().

```c
/* test_control.c - starter unit tests for control.c / control.h
 *
 * Build and run from the repository root (PowerShell):
 *   gcc -O2 -Wall -I. test_control.c control.c -o test_control.exe -lm
 *   .\test_control.exe
 *
 * These tests check behaviour that EVERY correct line follower must have,
 * so they do not depend on your gains. Keep them, then add your own tests
 * in the "YOUR TESTS" section. Exit code 0 = all passed, 1 = a test failed.
 */
#include <stdio.h>
#include <stdint.h>
#include "control.h"

#if NUM_SENSORS != 5
#error "These tests assume 5 sensors"
#endif

static int checks = 0, failures = 0;

#define CHECK(cond, msg) do { checks++; if (!(cond)) { failures++; \
    printf("    FAIL (line %d): %s\n", __LINE__, msg); } } while (0)

/* Sensor patterns, written PA4..PA0 (right ... left), 1 = line seen */
#define P_CENTER  0x04u   /* 00100 */
#define P_RIGHT1  0x08u   /* 01000 */
#define P_RIGHT2  0x10u   /* 10000 */
#define P_LEFT1   0x02u   /* 00010 */
#define P_LEFT2   0x01u   /* 00001 */
#define P_NONE    0x00u   /* 00000: no sensor sees the line */

/* Swap left and right: 00001 <-> 10000, 01100 <-> 00110, ... */
static uint8_t mirror(uint8_t p)
{
    uint8_t m = 0, i;
    for (i = 0; i < 5; i++)
        if (p & (1u << i)) m |= (uint8_t)(1u << (4 - i));
    return m;
}

/* Run n control steps with the same sensor pattern; return the last outputs */
static void run(ctrl_t *c, uint8_t sensors, int n, int16_t *l, int16_t *r)
{
    int i;
    for (i = 0; i < n; i++) ctrl_step(c, sensors, l, r);
}

static int in_range(int16_t v) { return v >= 0 && v <= 255; }

/* ------------------------------------------------------------------ */
static void test_line_error(void)
{
    uint8_t found = 0, p;
    int ok_found = 1, ok_mirror = 1;

    CHECK(line_error(P_CENTER, &found) == 0, "centered line must give error 0");
    CHECK(found == 1, "centered line must be reported as found");

    CHECK(line_error(P_LEFT2, &found) < 0, "far-left line: error must be negative");
    CHECK(line_error(P_RIGHT2, &found) > 0, "far-right line: error must be positive");

    /* the further to the right the line is, the bigger the error */
    CHECK(line_error(P_LEFT2, &found) < line_error(P_LEFT1, &found),
          "error must grow from left to center");
    CHECK(line_error(P_LEFT1, &found) < line_error(P_CENTER, &found),
          "error must grow from left to center");
    CHECK(line_error(P_CENTER, &found) < line_error(P_RIGHT1, &found),
          "error must grow from center to right");
    CHECK(line_error(P_RIGHT1, &found) < line_error(P_RIGHT2, &found),
          "error must grow from center to right");

    line_error(P_NONE, &found);
    CHECK(found == 0, "found must be 0 when no sensor sees the line");

    /* every other pattern: found = 1, and its mirror gives the opposite error */
    for (p = 1; p < 32; p++) {
        uint8_t fa = 0, fb = 0;
        int8_t a = line_error(p, &fa);
        int8_t b = line_error(mirror(p), &fb);
        if (fa != 1 || fb != 1) ok_found = 0;
        if (a != (int8_t)(-b)) ok_mirror = 0;
    }
    CHECK(ok_found, "found must be 1 whenever a sensor sees the line");
    CHECK(ok_mirror, "mirrored patterns must give opposite errors");
}

/* ------------------------------------------------------------------ */
static void test_steering(void)
{
    ctrl_t c;
    int16_t l = 0, r = 0, l1, r1, l2, r2;
    uint8_t p;
    int ok = 1;

    ctrl_init(&c); run(&c, P_CENTER, 5, &l, &r);
    CHECK(l == r, "centered line: both wheels get the same duty");
    CHECK(l > 0, "centered line: the car must drive forward");

    ctrl_init(&c); run(&c, P_RIGHT1, 5, &l, &r);
    CHECK(l > r, "line right: the left wheel must be faster");
    ctrl_init(&c); run(&c, P_RIGHT2, 5, &l, &r);
    CHECK(l > r, "line far right: the left wheel must be faster");
    ctrl_init(&c); run(&c, P_LEFT1, 5, &l, &r);
    CHECK(r > l, "line left: the right wheel must be faster");
    ctrl_init(&c); run(&c, P_LEFT2, 5, &l, &r);
    CHECK(r > l, "line far left: the right wheel must be faster");

    /* the further away the line, the stronger the turn */
    ctrl_init(&c); run(&c, P_RIGHT1, 5, &l1, &r1);
    ctrl_init(&c); run(&c, P_RIGHT2, 5, &l2, &r2);
    CHECK((l2 - r2) >= (l1 - r1), "a farther line must turn at least as hard");

    /* mirrored sensors give mirrored wheels */
    for (p = 1; p < 32; p++) {
        ctrl_init(&c); run(&c, p, 5, &l1, &r1);
        ctrl_init(&c); run(&c, mirror(p), 5, &l2, &r2);
        if (l1 != r2 || r1 != l2) ok = 0;
    }
    CHECK(ok, "mirrored sensor patterns must give mirrored wheel duties");
}

/* ------------------------------------------------------------------ */
static void test_output_limits(void)
{
    ctrl_t c;
    int16_t l, r;
    uint32_t seed = 12345u;
    int i, ok = 1;

    ctrl_init(&c);
    for (i = 0; i < 5000; i++) {            /* repeatable random sensors */
        seed = seed * 1664525u + 1013904223u;
        ctrl_step(&c, (uint8_t)((seed >> 16) & 0x1Fu), &l, &r);
        if (!in_range(l) || !in_range(r)) ok = 0;
    }
    CHECK(ok, "left and right duty must always stay inside 0..255");
}

/* ------------------------------------------------------------------ */
static void test_lost_line(void)
{
    ctrl_t c;
    int16_t l = 0, r = 0;
    int16_t right_l = 0, right_r = 0, left_l = 0, left_r = 0;
    int i, ok = 1, diff;

    /* a long time without a line must still give valid duties */
    ctrl_init(&c); run(&c, P_CENTER, 3, &l, &r);
    for (i = 0; i < 300; i++) {
        ctrl_step(&c, P_NONE, &l, &r);
        if (!in_range(l) || !in_range(r)) ok = 0;
    }
    CHECK(ok, "duty must stay inside 0..255 while the line is lost");

    /* What the car does when no sensor sees the line is the team's decision:
     * over a gap it may coast straight, at a sharp corner it may turn hard
     * back toward the line, and both are correct. What is not free is the
     * side. The car must use the side the line was last seen on, so drive it
     * once with the line last seen on the right and once with the line last
     * seen on the left, and require the two lost-line outputs to differ. */
    ctrl_init(&c); run(&c, P_RIGHT2, 3, &l, &r);
    for (i = 0; i < 10; i++) ctrl_step(&c, P_NONE, &right_l, &right_r);

    ctrl_init(&c); run(&c, P_LEFT2, 3, &l, &r);
    for (i = 0; i < 10; i++) ctrl_step(&c, P_NONE, &left_l, &left_r);

    CHECK(right_l != left_l || right_r != left_r,
          "line lost: the car must use the side it was last seen on");

    /* the line comes back in the center: the car goes straight again */
    ctrl_init(&c); run(&c, P_LEFT2, 3, &l, &r);
    run(&c, P_NONE, 20, &l, &r);
    run(&c, P_CENTER, 20, &l, &r);
    diff = l - r; if (diff < 0) diff = -diff;
    CHECK(diff <= 10, "line found again: the car must go straight again");
}

/* ------------------------------------------------------------------ */
static void test_init(void)
{
    ctrl_t a, b;
    int16_t la, ra, lb, rb;

    ctrl_init(&a); run(&a, P_RIGHT2, 10, &la, &ra);    /* dirty the state ...     */
    ctrl_init(&a); ctrl_step(&a, P_RIGHT1, &la, &ra);  /* ... reset it, then step */
    ctrl_init(&b); ctrl_step(&b, P_RIGHT1, &lb, &rb);  /* fresh one, same step    */
    CHECK(la == lb && ra == rb, "ctrl_init must reset the whole state");
}

/* ==================================================================
 *                           YOUR TESTS
 * Add at least three tests of your own, and call them from main().
 * Ideas:
 *   - sharp corner: line far right, then lost -> pivot toward the right
 *   - gap in the line after being centered     -> keep going straight
 *   - your own gains: pattern 01100 turns less than pattern 10000
 *
 * Template:
 *
 * static void test_my_first_test(void)
 * {
 *     ctrl_t c;
 *     int16_t l, r;
 *     ctrl_init(&c);
 *     run(&c, 0x0Cu, 5, &l, &r);            // 01100
 *     CHECK(l > r, "slightly right: the left wheel must be faster");
 * }
 * ================================================================== */

#define RUN(fn) do { int before = failures; fn(); \
    printf("%-22s %s\n", #fn, failures == before ? "ok" : "FAILED"); } while (0)

int main(void)
{
    printf("=== test_control ===\n");
    RUN(test_line_error);
    RUN(test_steering);
    RUN(test_output_limits);
    RUN(test_lost_line);
    RUN(test_init);
    /* RUN(test_my_first_test); */

    printf("\n%d checks, %d failed\n", checks, failures);
    printf("%s\n", failures == 0 ? "ALL TESTS PASSED" : "SOME TESTS FAILED");
    return failures == 0 ? 0 : 1;
}
```
