# Learning Phase Graduation Project — Autonomous Line-Follower Car

**IEEE RAS CUSB — Embedded Systems Committee**
Season October 2026 – September 2027
Prepared by Eyad Mostafa Atwa, Committee's Head

## 1. What is the project?

The learning-phase graduation project is an **autonomous line-follower car** built around an **ATmega32** microcontroller. Each team designs the firmware, wires the hardware in simulation, and proves that the car follows a line, stops in front of obstacles, and can also be driven manually. **Nothing is built physically.**

The whole project is verified in simulation in two layers:

- **Proteus** shows that the firmware and the hardware behave correctly (pins, PWM, serial link).
- **A PC track simulator** shows that your control logic really keeps the car on a curved, difficult track.

The project brings together every topic of the learning phase: embedded C and registers, digital I/O, timers and PWM, UART, state machines and testing. It is also your **first team project with Git**.

## 2. Teams and branches

Each team works on its own branch of this repository. Work only on your team's branch.

| Team | Vice head | Code | Branch |
| --- | --- | --- | --- |
| Team 1 | Mohammed Yasser | MY | `team-1-vh-my` |
| Team 2 | Mariam Samy | MM | `team-2-vh-mm` |
| Team 3 | Saja Abu El Magd | SM | `team-3-vh-sm` |

> **Branch names.** The brief's section 3.2 calls the branches `team-01`, `team-02`, `team-03`. The real branch names in this repository are the three in the table above (`team-1-vh-my`, `team-2-vh-mm`, `team-3-vh-sm`). Use these.

## 3. Objectives

- Apply embedded C on a complete system: registers, Timer1 PWM, UART and digital I/O.
- Keep the control logic separate from the hardware, so that it can be tested on a PC.
- Verify the work in two ways: hardware simulation in Proteus and a closed-loop simulation on a track.
- Work as a team with Git: one branch per team, and every member contributes.
- Present and explain the work like an engineer, not only make it run.

## 4. System overview

| Block | In the simulation | Job |
| --- | --- | --- |
| Controller | ATmega32 running at 8 MHz | Runs the firmware: reads the sensors, decides, drives the motors. |
| Line sensors | Five logic toggles (IR sensor array) | Tell the controller where the line is under the car. |
| Motor driver | L293D with two DC motors | Left and right wheels: direction pins plus a PWM enable pin for speed. |
| Manual link | UART 9600 baud into a Virtual Terminal | Stands in for the Bluetooth module (HC-05). Receives commands, sends status. |
| Obstacle input | A switch on PB1 | Stands in for the ultrasonic sensor: closed means an obstacle is in front. |
| Mode input | A switch on PB0 | Selects autonomous or manual mode. |

## 5. Required features

Every team must implement all seven features below. They are the minimum for a complete project.

| ID | Feature | What it means |
| --- | --- | --- |
| R1 | Line following | Read the five sensors, compute the line position, and use PD control (or better) to set the left and right motor speeds. |
| R2 | Motor control | Timer1 fast PWM for speed, L293D input pins for direction. Forward and reverse both work. |
| R3 | Obstacle stop | In autonomous mode, both motors stop while the obstacle switch (PB1) is closed. |
| R4 | Mode switching | PB0 closed = manual mode, PB0 open = autonomous mode. It can be changed at any time. |
| R5 | Manual control | Over UART: `F` forward, `B` backward, `L` left, `R` right, `S` stop, `+` and `-` change the speed. Lower case works too. |
| R6 | Status report | About every 100 ms, print the mode, the obstacle flag, the sensor pattern and the left and right duty values. |
| R7 | Testable control logic | The control code lives in `control.c` and `control.h` with no AVR registers, follows the interface in section 7, and has unit tests that run on the PC. |

### Bonus features (optional)

- LCD status screen showing the mode, speed and obstacle state.
- Run log saved in external I2C EEPROM (speed and number of obstacles avoided), read back after a reset.
- Handling of sharp corners and gaps in the line, and slowing down in corners.
- Full PID with an integral term and anti-windup.
- Servo steering for sharper turns.

## 6. Fixed pin map

Use exactly this pin map. It is fixed so that the head can load any team's `.hex` file into the same reference circuit.

| Signal | ATmega32 pin | Connected to | Notes |
| --- | --- | --- | --- |
| Line sensors 1 to 5 | PA0 to PA4 | Five logic toggles | 1 = line detected. PA0 is the leftmost sensor, PA4 the rightmost. |
| Mode switch | PB0 | Switch to ground | Closed = manual. Use the internal pull-up. |
| Obstacle switch | PB1 | Switch to ground | Closed = obstacle. Use the internal pull-up. |
| Left motor direction | PC0, PC1 | L293D IN1, IN2 | Forward = PC0 high, PC1 low. |
| Right motor direction | PC2, PC3 | L293D IN3, IN4 | Forward = PC2 high, PC3 low. |
| Left motor speed | PD5 (OC1A) | L293D ENABLE1 | Timer1 fast PWM, 8-bit. |
| Right motor speed | PD4 (OC1B) | L293D ENABLE2 | Timer1 fast PWM, 8-bit. |
| Serial link | PD0 (RXD), PD1 (TXD) | Virtual Terminal | 9600 baud, 8 data bits, no parity, 1 stop bit. |

The microcontroller runs from the internal 8 MHz clock, so `F_CPU` is `8000000UL`.

## 7. How the control works

The five sensors give one byte: bit 0 is the leftmost sensor and bit 4 the rightmost, and a 1 means that sensor sees the line.

From this byte you compute a line position (an error):

- Error = 0 when the line is centered.
- Negative when the line is to the left.
- Positive when the line is to the right.

A simple way is to give the sensors weights such as **−20, −10, 0, +10, +20** and average the weights of the sensors that see the line.

Then turn toward the line:

```
left  = base + correction
right = base - correction

where correction = Kp * error + Kd * (error - previous error)
```

Clamp both outputs to **0..255**, because they are PWM duty values.

Decide what to do when no sensor sees the line (a gap, a corner, or a lost car). This is where good controllers differ from average ones.

This is a starting point, not the only answer. Choose your own gains and ideas, and test them. Tuning is part of the project.

## 8. Required software interface

The track simulator and the head's tests call your control code through these functions. Keep the names, the types and the meaning of the arguments.

```c
#define NUM_SENSORS 5

typedef struct {
    /* your own state: previous error, ... */
} ctrl_t;

/* sensors: bit0 = leftmost ... bit4 = rightmost, 1 = line seen.
   returns the line position; *found = 0 when no sensor sees the line */
int8_t line_error(uint8_t sensors, uint8_t *found);

void ctrl_init(ctrl_t *c);

/* called every 10 ms; outputs left/right PWM duty 0..255 */
void ctrl_step(ctrl_t *c, uint8_t sensors, int16_t *left, int16_t *right);
```

`control.c` and `control.h` must not use any AVR register or header (no `<avr/io.h>`), so that they compile with both `avr-gcc` and the PC compiler `gcc`. Everything that touches hardware stays in `main.c`.

## 9. Timeline

| Week | Learning-phase focus | Project milestone |
| --- | --- | --- |
| Nov W4 | C for teaching and embedded concepts | Install all the software, join the repository, create the project skeleton (Studio project and Proteus schematic). |
| Dec W1 | AVR architecture, DIO, LCD, interrupts, timers | Read the sensors and the two switches, build a 10 ms control loop. |
| Dec W2 | PWM, ADC, UART, Bluetooth, EEPROM | Motor driver with PWM, UART commands and status report, first version of the control logic. |
| Dec W3 | Control, state machines and final project | Tune the controller, finish the unit tests and the track simulation, collect the evidence, prepare the presentation. |

Exact submission dates are announced by the head.

## 10. Deliverables

### 10.1 What every team must deliver

| # | Deliverable | Details |
| --- | --- | --- |
| D1 | Git repository work | All work is pushed to your team's branch (rules in section 11). Every member has his own commits. |
| D2 | Firmware | `main.c`, `control.c`, `control.h`, and the built `.hex` file. It must build without errors and follow the pin map. |
| D3 | Unit tests | `test_control.c`, which runs on the PC and passes. It covers at least: centered line, line on the left, line on the right, line lost, and output limits (0..255). |
| D4 | Proteus project | The `.pdsprj` file with the circuit wired as in section 6, loading your `.hex`. |
| D5 | Simulation evidence | Screenshots of the terminal output, the oscilloscope (PWM) and the manual-mode tests, plus a test log table: input, expected result, observed result. |
| D6 | Track simulation result | The printed output of the track simulator on the sample track, and the path plot (`path_hard.png`). |
| D7 | README.md | Team members and who did what, how to build and run everything, your design decisions, known problems, and which AI tools you used and for what. |
| D8 | Presentation | Slides prepared by the whole team, plus a live demo (section 12). |

## 11. Repository and Git rules

I will create the repository. Each team will have its own branch, named `team-01`, `team-02`, and so on, and **every member must push his own work** to the team branch.

- Work only on your team's branch. Do not push to `main` or to another team's branch.
- Commit often, with clear messages such as "Add PD control and unit tests". One huge commit at the end is not acceptable.
- Each member commits under his own name, so contributions are visible. A member without commits has no work to be graded on.
- No force pushes.
- Run `git pull` before you push.
- Do not commit generated files such as `.exe`, `.elf`, `.csv` or the `.venv` folder. The `.hex` file is the exception: commit it.

Use this folder structure on your branch:

```
firmware/
    main.c
    control.c
    control.h
    <your>.hex
tests/
    test_control.c
proteus/
    LineFollower.pdsprj
evidence/
    screenshots + test log
docs/
    README.md
    presentation
sim/
    sim_hard.c
    plot_hard.py      (provided by the head)
```

The six folders already exist on each team branch (with a `.gitkeep` so the branch is not empty). Put your files inside them.

## 12. Presentation (whole team)

A presentation is **required from the whole team**. Every member presents his own part and answers questions about it. Cover at least:

- The problem and the system architecture, including the pin map.
- How your control logic works and how you tuned it.
- How you tested it: unit tests, Proteus tests, track simulation.
- A live demo: the Proteus simulation and the track simulation.
- The problems you met, what you learned, and who did what.

Make the slides in PowerPoint or Google Slides. Slide count and time per team are announced by the head.

## 13. Software you need

### 13.1 Summary

| Software | Used for | Where to get it |
| --- | --- | --- |
| Git and a GitHub account | Pushing your work to the team branch | git-scm.com and github.com |
| Microchip Studio 7.0 | Writing and building the firmware (`.hex`) | microchip.com/studio |
| Proteus 8 (Labcenter) | Hardware simulation | labcenter.com, or your faculty lab |
| GCC for Windows | Unit tests and the track simulator on the PC | WinLibs (via `winget`), or MSYS2 |
| Python 3 and matplotlib | Plotting the track simulation | python.org |

### 13.2 Git and GitHub

1. Create a GitHub account and send your username to the head, so you can be added to the repository.
2. Install Git from git-scm.com with the default options.
3. Open PowerShell and set your identity once:

```powershell
git config --global user.name "Your Name"
git config --global user.email "you@example.com"
```

Daily workflow (replace `team-01` with your team's branch):

```powershell
git clone <repository-link>
cd <repository-name>
git checkout team-01
git pull
# ... work, then save and share it:
git add .
git commit -m "Add PD control and unit tests"
git push origin team-01
```

### 13.3 Microchip Studio 7.0

Microchip Studio is for Windows only. The current release is **7.0.2594**.

1. Download it from the Microchip website; the offline installer (about **1 GB**) is the safer choice.
2. Install all pending Windows updates, free at least **6 GB** of disk space, and unplug USB boards and programmers.
3. Right-click the installer and choose **Run as administrator**.
4. In the architecture list keep **AVR 8-bit** and uncheck SAM (ARM) to save time and space.
5. Finish, then restart if asked.
6. Create a project: **File → New → Project → GCC C Executable Project**, choose the device **ATmega32**.
7. Add your files: right-click the project → **Add → Existing Item** for `control.c` and `control.h`, and put your code in `main.c`.
8. Turn on optimization (needed for `_delay_ms()` to time correctly): right-click the project → **Properties**, set **Configuration** to **All Configurations**, then **Toolchain → AVR/GNU C Compiler → Optimization**, and choose **Optimize for size (-Os)**.
9. Define the clock either with `#define F_CPU 8000000UL` at the top of `main.c`, or in **AVR/GNU C Compiler → Symbols** as `F_CPU=8000000UL`. Do not do both.
10. Build with **Build → Rebuild Solution**. The output window must end with "Build succeeded" and no warnings about `F_CPU` or `_delay_ms`.
11. Your hex file is in the project folder, under `Debug\<ProjectName>.hex`.

### 13.4 Proteus

Install Proteus 8 from Labcenter Electronics (labcenter.com) with a valid license, for example the licensed copy in your faculty lab. If you cannot get access to Proteus, tell the head early, **before the second week of the learning phase**.

### 13.5 GCC for the PC

Microchip Studio builds for the chip, not for your laptop, so you need a second compiler for the unit tests and the track simulator. Open PowerShell and run:

```powershell
winget install BrechtSanders.WinLibs.POSIX.UCRT
```

Close PowerShell and open a new window, so that the PATH is refreshed. Check the install with `gcc --version`. It must print a version number. If `winget` cannot find the package, run `winget search winlibs` and use the exact ID it shows, or install MSYS2 from msys2.org instead.

### 13.6 Python and matplotlib

Install Python 3 from python.org and tick **Add python.exe to PATH**. Then create a private environment once in the repository folder, so that no other Python on your laptop can interfere:

```powershell
py -3 -m venv .venv
.venv\Scripts\python.exe -m pip install matplotlib
```

Always run the plot script with `.venv\Scripts\python.exe`, not with the plain `python` command.

## 14. How to simulate your work

Use both layers. Proteus proves that the firmware drives the hardware correctly. The track simulator proves that the control logic keeps the car on the line. Neither one alone is enough.

### 14.1 Layer 1: Proteus

#### Build the circuit

Create a new schematic and press `P` to pick these parts:

| Part | Search name in Proteus | Wiring |
| --- | --- | --- |
| Microcontroller | `ATMEGA32` | Pins as in the pin map (section 6). |
| H-bridge | `L293D` | IN1 to IN4 on PC0 to PC3, ENABLE1 on PD5, ENABLE2 on PD4. Supply both VCC pins and the ground pins. |
| Two DC motors | `MOTOR` | Left on OUT1 and OUT2, right on OUT3 and OUT4. |
| Five sensor toggles | `LOGICTOGGLE` (or `LOGIC STATE`) | PA0 (leftmost) to PA4 (rightmost). |
| Two switches | `SWITCH` | PB0 and PB1, the other side to ground. No resistors: the firmware enables the pull-ups. |
| Virtual Terminal | Virtual Instruments Mode | TXD of the MCU to RXD of the terminal, and RXD to TXD. Set 9600 baud, 8 data bits, no parity, 1 stop bit. |
| Oscilloscope | Virtual Instruments Mode | Channel A on PD5, channel B on PD4. |

#### Load the program and run

1. Double-click the ATmega32. For **Program File**, browse to your `.hex` file.
2. Set **Clock Frequency** to **8MHz** and the clock fuses (CKSEL) to the internal 8 MHz option.
3. Press the **Play** button at the bottom left. The terminal window opens and the status lines appear.
4. Click a sensor toggle or a switch while the simulation runs to change its value.
5. Stop the simulation before you edit the circuit, and press Play again after you rebuild the hex.

#### Test checklist

Run every test, take a screenshot, and record the result in your test log (D5).

| Test | Expected result |
| --- | --- |
| Start-up | Status lines appear in the terminal about every 100 ms. |
| Line centered (`00100`) | Left and right duty are equal. |
| Line to the right (`01100`, `01000`, `10000`) | Left duty is larger than right duty, and the difference grows as the line moves to the right. |
| Line to the left (`00110`, `00010`, `00001`) | The mirror image: right duty larger than left duty. |
| PWM on the oscilloscope | The duty cycles on PD5 and PD4 change with the pattern and match the printed values. |
| Obstacle | Close PB1 in autonomous mode: both duties go to 0. |
| Manual mode | Close PB0. `F`: both wheels forward. `B`: both reverse. `L` and `R`: one wheel slower. `S`: stop. `+` and `-`: speed changes. |
| Mode switch | Opening PB0 returns to autonomous mode at any time. |

### 14.2 Layer 2: unit tests on the PC

Run these from the `tests` folder of your repository:

```powershell
gcc -O2 -Wall -I..\firmware test_control.c ..\firmware\control.c -o test_control.exe -lm
.\test_control.exe
```

All tests must pass, and the compiler must print no warnings.

### 14.3 Layer 2: closed-loop track simulation

The head provides `sim_hard.c` and `plot_hard.py` in the `sim` folder. The simulator builds a track, drives a virtual car on it using **your** `control.c`, and reports how it went. Run it from the `sim` folder:

```powershell
gcc -O2 -Wall -I..\firmware sim_hard.c ..\firmware\control.c -o sim_hard.exe -lm
.\sim_hard.exe
..\.venv\Scripts\python.exe plot_hard.py
```

It prints a report like this one:

```
progress           : 99 %
max dist to line   : 5.2 cm
steps off track    : 2 (farther than 5 cm)
result             : FINISHED
```

- `FINISHED` means the car reached the end of the track while staying on the line.
- `DERAILED` means the car lost the line for more than 1.2 seconds.
- `TIMEOUT` / `STUCK` means it did not get to the end in time.

The plot shows the track in black, any gap in the line in red, and the path of the car in blue. Put it in your evidence and your slides.

Do not tune only for the sample track. Change the track in `build_track()` inside `sim_hard.c`, make your own harder tracks, and make your controller work on all of them. The Surprise Track will be a track you have not seen.

## 15. How to start on your team's branch

Replace the branch name with your team's branch (`team-1-vh-my`, `team-2-vh-mm`, `team-3-vh-sm`). The example uses Team 1:

```powershell
git clone https://github.com/Eyad-Attwa231/ieee-ras-cusb-embedded-committee-learning-phase-project.git
cd ieee-ras-cusb-embedded-committee-learning-phase-project
git checkout team-1-vh-my
git pull
```

Then create your Microchip Studio project and your Proteus schematic inside `firmware/` and `proteus/`, and push your work:

```powershell
git add .
git commit -m "Add project skeleton and first control loop"
git push origin team-1-vh-my
```

## 16. AI usage and academic integrity

**Normal AI usage is allowed.** You may use AI tools to explain a concept, find a bug, suggest test cases, or improve your wording.

There are AI detectors for code. Your submitted code will be checked with AI detectors. Because of this:

- You must understand every line you submit and be able to explain it.
- Any member can be asked about any part of the code during the presentation.
- Do not paste a complete solution that you cannot explain. If the detector flags your code, you will be asked to explain it, and an explanation you cannot give counts against you.
- Write in your README which AI tools you used and for what.
- Do not copy code from another team or from the internet without saying so.

Following the IEEE code of conduct includes being honest about the origin of your work.

## 17. Grading and the Surprise Track

Grading is based on all the deliverables (D1 to D8) and on the Surprise Track. The weight of each part is announced by the head.

| Item | What is checked |
| --- | --- |
| D1 Repository | Team branch used correctly, clear commits from every member, folder structure. |
| D2 Firmware | Builds without errors, follows the pin map, implements R1 to R7, readable code, original code. |
| D3 Unit tests | They run, they pass, and they cover the required cases. |
| D4 Proteus project | Correct wiring, loads your hex, runs. |
| D5 Evidence | Complete test log with screenshots, and the observed results match the expected ones. |
| D6 Track simulation | The result on the sample track and the path plot. |
| D7 README | Clear, complete and honest, including the AI usage. |
| D8 Presentation | Clear explanation, every member presents, and questions are answered. |
| Surprise Track | How your controller performs on a hidden track (below). |

### The Surprise Track

The Surprise Track is a hidden track designed by me. It is revealed only at the evaluation. I will run each team's submitted control code on it with the same simulator, and look at whether the car finishes, how far it strays from the line, and how long it loses the line.

You will not know the shape in advance. It may contain curves, sharp turns and breaks in the line, so a controller that is only tuned for one track will fail. Build and test on many different tracks.

Good luck, and enjoy building it.
