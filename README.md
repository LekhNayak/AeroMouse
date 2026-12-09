# Aero Mouse v1

A Bluetooth HID mouse glove: XIAO nRF52840 Sense in a pod on the back of the hand, fabric fingertip electrodes, MAX17048 fuel gauge, DRV2605L + LRA haptics, a 0.91" OLED, 600 mAh LiPo. This repo has the firmware and the L0 logic simulator from the v1 system specification.

## Layout

```
firmware/
  src/core/        logic core: gestures, motion, battery, haptic map (pure C++, no Arduino)
  src/hal/         glove hardware: BLE HID service, MAX17048, DRV2605L, pin map
  src/main.cpp     glove firmware entry (PlatformIO)
  sim/aero_sim.cpp L0 simulator: runs the core against scripted sensor traces
  host_tests/      unit tests for the core
  CMakeLists.txt   PC build (aero_sim, tests)
  platformio.ini   glove build
scenarios/         L0 scenarios, each with its own pass/fail checks
tools/plot.py      plots a simulator trace
docs/              build guide, diagrams (docs/img), image prompts
```

The glove and the simulator compile the same `src/core`, so what passes in L0 is the code that runs on the glove.

## L0: simulate on a PC

Needs CMake and a C++17 compiler (Visual Studio 2022 works), plus Python with matplotlib for plots.

```
cmake -S firmware -B build && cmake --build build
ctest --test-dir build
./build/aero_sim scenarios/clutch_sweep.json --out out/clutch_sweep.csv
python tools/plot.py out/clutch_sweep.csv
```

`ctest` runs the unit tests and every scenario; currently 13/13 pass.

| Scenario | Spec check | Passes when |
|---|---|---|
| `still_hand` | R2 | zero cursor motion with tremor and gyro bias, clutch open |
| `clutch_sweep` | R3 | motion starts/stops within 10 ms of the clutch; travel within ±10% of gain × angle |
| `roll_compensation` | roll | same travel at 0°, 30°, −45°, 70° wrist roll (±5%) |
| `click_during_motion` | R4 | zero delta for 150 ms after a click |
| `double_click` | double click | two clicks within 500 ms, no motion between |
| `contact_bounce` | bounce | chattering contacts give one click |
| `ble_drop` | R11 | link drop releases all buttons; held contact ignored after reconnect |
| `gyro_bias_drift` | drift | < 5 px over 60 s with clutch held and drifting bias |
| `battery_thresholds` | R6, R8 | level reports on 5% steps; warnings at 15% and 5%; sleep at 2% |
| `haptic_triggers` | R7 | correct cue per event; slide and voice keys |
| `scroll_zoom` | modes | scroll, pan and Ctrl+wheel zoom from ring hold |
| `screen_timeout` | OLED | lit at power-up, off after 8 s idle, lit again on a contact |

A scenario is a JSON file: contacts per pad (with optional `bounce_ms`), hand yaw/pitch segments, IMU bias, drift, noise and tremor, roll variants, link drops, battery drain, and a `checks` list. Copy one to build a new case.

## Gestures

| Gesture | Contact | Result | Haptic |
|---|---|---|---|
| Move | index side + middle side (clutch) | cursor follows the hand | none |
| Click | thumb + index | left click | sharp click |
| Right click | thumb + middle | right click | double click |
| Drag | thumb + index held ≥ 300 ms | button held; hand moves cursor | click on press and release |
| Mode | pinky tap | 1 Scroll → 2 Zoom → 3 Slides | N buzzes |
| Voice | pinky hold 600 ms | Win+H (Windows voice typing) | two soft bumps |
| Scroll | mode 1, ring held + tilt/turn | wheel / horizontal pan | – |
| Zoom | mode 2, ring held + tilt | Ctrl + wheel | – |
| Slides | mode 3, ring tap / hold | → next / ← back | sharp click |
| Connect | link up | – | soft bump |
| Low battery | 15% and 5% | Windows level updates | triple buzz |

Choices made where the spec left room (all in [config.h](firmware/src/core/config.h)):
- The blueprint's ring/pinky mapping wasn't available, so the mapping above is a first pass to adjust during tuning.
- During a drag the cursor moves without the clutch (`drag_moves_without_clutch`).
- Motion stays off for the first ~0.5 s after power-up while the gyro bias calibrates; keep the hand still.
- Contacts are sampled at 200 Hz and accepted after 2 equal samples (≤ 10 ms), with a 30 ms lockout.

## Build and test guide

[docs/BUILD_GUIDE.md](docs/BUILD_GUIDE.md) takes the glove from loose parts to a tested pod in ten stages, each with a pass/fail gate: pin map, breadboard layout with every wire, serial test commands, multimeter checks and troubleshooting.

| | |
|---|---|
| [Pin map](docs/img/01-xiao-pinout.svg) | [Schematic](docs/img/02-schematic.svg) |
| [Breadboard layout](docs/img/03-breadboard-layout.svg) | [Build stages](docs/img/04-build-stages.svg) |
| [Glove layout](docs/img/05-glove-layout.svg) | [Pod stack-up](docs/img/06-pod-stackup.svg) |

Image-generation prompts for hero shots and mockups are in [docs/IMAGE_PROMPTS.md](docs/IMAGE_PROMPTS.md).

![Breadboard layout](docs/img/03-breadboard-layout.svg)

## Screen (0.91" 128x32 SSD1306, I²C)

```
+--------------------------------+
| SCROLL                    87%  |   mode name, battery percent
|                                |
| READY                    [####]|   status, battery bar
+--------------------------------+
```

- **Status line:** `NO LINK` (not connected), `LOW BATTERY` (15% or less, percent blinks), `USB` (cable plugged in), otherwise `READY`.
- **Lit only when useful:** on at power-up and for 8 s after any contact, mode change, link change, USB plug or low-battery warning, then off. Change `screen_timeout_ms` in [config.h](firmware/src/core/config.h); 0 = always on (costs battery).
- **No cursor lag:** a redraw is ~12 ms of blocking I²C, so it happens only when the content changes and never while the cursor or scroll is live.
- **Wiring:** VCC → 3V3, GND → GND, SDA → D4, SCL → D5 (same bus as the gauge and haptics; addresses 0x3C, 0x36, 0x5A don't clash). If the display is upside down on your hand, set `-DAERO_OLED_ROTATION=2` in `platformio.ini`.
- **Cost / size (estimates, not listed prices):** about ₹150–300, 2–3 g, adds about 3–4 mm to the pod height. Budget stays inside the ₹4,435 buffered total.

## Glove firmware

PlatformIO lives in a project-local `.venv`; its toolchain and board packages go in `.venv/platformio`, so nothing is installed system-wide. One-time setup:

```
python -m venv .venv
.venv\Scripts\python -m pip install platformio
```

Then, from Git Bash (PowerShell: `$env:PLATFORMIO_CORE_DIR = "$PWD\.venv\platformio"`):

```
export PLATFORMIO_CORE_DIR="$PWD/.venv/platformio"
cd firmware
../.venv/Scripts/pio run -e xiao_ble_sense                # build
../.venv/Scripts/pio run -e xiao_ble_sense -t upload      # flash over USB-C
../.venv/Scripts/pio device monitor                       # commands: batt, imu, scan, pads, buzz <n>, help
```

The first build downloads about 675 MB (ARM GCC, Seeed nRF52 core, IMU library) and takes about 5 minutes; later builds take about 30 s.

Before first power-up (spec section 6):
- Check LiPo JST polarity against the XIAO pads with a multimeter.
- Check that the 3V3 pad can supply the haptic pulses; otherwise feed the DRV2605L from the battery rail and check I²C levels.
- Verify the charge-current pin for your board revision (`AERO_CHARGE_CURRENT_MA` in `platformio.ini`).
- After mounting the pod, run `imu` and fix `imu_mount` in [pins.h](firmware/src/hal/pins.h) until flat hand = roll ≈ 0, fingertips down = positive pitch, swing toward the thumb = positive yaw.
- After any change to the HID report map, remove the glove in Windows Bluetooth settings and pair again.

Haptic effect IDs (4, 7, 10, 15, 47) come from the DRV2605L ROM library table; confirm them on the real LRA. Optional LRA auto-calibration is in `platformio.ini`.

## Status

- L0 (simulator): written and passing.
- Firmware: compiles cleanly for `xiao_ble_sense` (RAM 6.5%, flash 19.4%, including the screen) but has not run on hardware yet. Next is spec build step 2: breadboard bring-up, then L3 (pairing, nRF Connect, latency video) and L4 (wear test).

## License

MIT, see [LICENSE](LICENSE).
