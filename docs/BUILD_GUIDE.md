# Aero Mouse v1: wiring, bring-up and test guide

Written for you, the builder. It takes the glove from loose parts to a tested pod, one stage at a time, so a fault is always in the last thing you added.

Everything marked *(est.)* is an estimate, not a measured or listed value. Anything marked *verify* is something I could not check without the hardware.

| Diagram | What it shows |
|---|---|
| [1. XIAO pinout](img/01-xiao-pinout.svg) | every pin the build uses |
| [2. Schematic](img/02-schematic.svg) | full wiring, power and battery |
| [3. Breadboard layout](img/03-breadboard-layout.svg) | where every part and wire goes (Stages 1 to 5) |
| [4. Build stages](img/04-build-stages.svg) | the roadmap and the gate for each stage |
| [5. Glove layout](img/05-glove-layout.svg) | patches, leads, pod, strap |
| [6. Pod stack-up](img/06-pod-stackup.svg) | layers, weights, footprint |

PNG copies of each are in [img/png/](img/png/).

---

## 0. Before you start

- **LiPo safety.** Use the protected cell from the BOM. Never short the leads, never charge it unattended the first time, and stop if it gets warm or puffy. Connect the battery last (Stage 5), with the slide switch OFF.
- **Cable.** Use a USB-C **data** cable. Charge-only cables power the board but the PC will never see a serial port.
- **Order.** Follow [Diagram 4](img/04-build-stages.svg). Do not start a stage until the gate of the previous one passes.
- **Fault rule.** If a gate fails, remove the last thing you added. If the fault stays, it was already there.

### Tools and extras you need beyond the BOM

| Item | Why |
|---|---|
| Multimeter with continuity beep and a mA range | every stage |
| 830-point breadboard + one mini (170-point) breadboard | main board and the "glove" stand-in |
| Male-male and male-female jumper wires | modules sit beside the board |
| 6 mm tactile buttons x 6 (5 + 1 spare) | contact simulator (Stage 2) |
| 5 x 1 kΩ resistors, 5 TVS diodes | already in the BOM (7 pairs) |
| Header pins, soldering iron, thin solder | XIAO and breakouts |
| Two alligator clips | testing fabric patch resistance (Stage 8) |
| 0.1 g kitchen scale | pod weight (Stage 7) |
| Phone with 240 fps video | latency test (Stage 9) |
| Windows PC with Bluetooth LE | pairing |

### Exact parts (what the diagrams and the image prompts assume)

| Part | Exact item | Size and weight | Source |
|---|---|---|---|
| Microcontroller | Seeed Studio **XIAO nRF52840 Sense** (IMU LSM6DS3TR-C and PDM mic on board, USB-C, 14 pins, onboard antenna) | 21 x 17.8 mm | Seeed wiki |
| Fuel gauge | **MAX17048 breakout**, taken to be the Adafruit board: two equivalent JST-PH ports, two STEMMA QT sockets, pins VIN, Bat, GND, SCL, SDA, INT, QStart, 10 kΩ pull-ups, green "on" LED | 25.7 x 20.3 x 7.2 mm, 2.6 g | retailer listing, Adafruit guide |
| Haptic driver | **DRV2605L breakout**, taken to be the Adafruit board: VIN, GND, SCL, SDA, INT, Motor + and -, two STEMMA QT sockets, 10 kΩ pull-ups, green "on" LED, header strip supplied loose | 25.8 x 17.8 x 4.6 mm, 1.7 g | retailer listing, Adafruit guide |
| Motor | 8 to 10 mm **LRA** coin motor, two thin leads | about 10 mm round, about 3.5 mm thick *(est.)* | BOM estimate |
| Screen | **0.91 in 128 x 32 SSD1306** I²C OLED module, 4-pin (GND, VCC, SCL, SDA is the common order) | 36 to 41 mm x about 12 mm, varies by maker | retailer listings |
| Battery | **600 mAh protected LiPo, type 503040**, 2 wires and a JST plug | 5 x 30 x about 42 mm typical (some listings say 40) | retailer listings |
| Switch | small SPDT **slide switch**, in the + battery lead | a few mm | BOM |
| Contacts | **6 mm tactile buttons** (bench only), **1 kΩ** resistors (brown, black, red), TVS diodes | | |
| Glove | stretch glove, silver-grey **conductive fabric**, **conductive thread**, 30 AWG silicone leads | | BOM |

I assumed the Adafruit versions of the two breakouts because they are the documented ones. **If you bought a different brand, your boards will differ in size, colour and pin names:** measure them, and adjust the rows above.

---

## 1. Master pin map

Pin numbers are the Arduino names on the XIAO. See [Diagram 1](img/01-xiao-pinout.svg).

| XIAO pin | MCU pin | Net | Goes to | Notes |
|---|---|---|---|---|
| D0 | P0.02 | Index pad | 1 kΩ, then index fingertip patch | left click and drag; also the deep-sleep wake pin |
| D1 | P0.03 | Index side | 1 kΩ, then index side patch | touches the middle-side patch = clutch |
| D2 | P0.28 | Middle pad | 1 kΩ, then middle fingertip patch | right click |
| D3 | P0.29 | Ring pad | 1 kΩ, then ring fingertip patch | mode action |
| D6 | P1.11 | Pinky pad | 1 kΩ, then pinky fingertip patch | tap = next mode, hold = voice |
| D4 | P0.04 | SDA | MAX17048, DRV2605L, OLED | one shared I²C bus |
| D5 | P0.05 | SCL | MAX17048, DRV2605L, OLED | one shared I²C bus |
| D10 | P1.15 | DRV2605L EN | DRV2605L EN (optional) | firmware drives it HIGH; see section 2.4 |
| D9 | P1.14 | MAX17048 ALRT | not wired | firmware does not use it |
| D7, D8 | P1.12, P1.13 | free | | |
| 3V3 | | 3.3 V | gauge, haptic, OLED | the only supply for the modules |
| GND | | ground | everything, plus thumb and middle-side patches | |
| 5V | VBUS | USB 5 V | nothing | do not power modules from it |
| BAT+ / BAT- | | battery | LiPo through the slide switch | pads on the underside |

On the board itself (no wiring): IMU LSM6DS3TR-C on the internal I²C bus, charge-current pin P0.13 (set to 100 mA by the firmware), battery sense P0.14 / P0.31.

**I²C addresses:** MAX17048 `0x36`, OLED `0x3C`, DRV2605L `0x5A`. They do not clash. The IMU is on a separate internal bus.

---

## 2. Wiring in words

### 2.1 Power
Every module takes 3V3 and GND from the XIAO. The 5V pin is USB voltage: leave it unconnected.

### 2.2 I²C bus
SDA and SCL are shared by all three modules. Most breakouts carry their own pull-up resistors; three in parallel is normal and fine at 3.3 V. With power OFF, measure between SDA and 3V3: expect roughly 1.5 to 5 kΩ. Below about 1 kΩ means too many pull-ups (remove them from one or two modules). Open circuit means none (add 4.7 kΩ from SDA and SCL to 3V3).

### 2.3 Electrode channel (repeat for D0, D1, D2, D3, D6)
```
XIAO pin ──[1 kΩ]──●── lead to patch
                   │
                  TVS
                   │
                  GND
```
The XIAO's internal pull-up (about 13 kΩ) holds the pin at 3.3 V. A closed contact to a ground-tied patch pulls it to about 0.24 V. Put the 1 kΩ and the TVS inside the pod, right at the XIAO, with the TVS on the lead side of the resistor.

**What contact resistance is allowed.** The pin reads LOW below 0.3 x 3.3 V = 0.99 V. With 1 kΩ in series, that needs the contact (patch to patch, plus lead) to stay under about **4.5 kΩ**. Aim for **under 1 kΩ** for a safe margin. When open, leakage between a patch and ground (sweat, damp fabric) must stay above about **33 kΩ** or the pin will not read HIGH.

### 2.4 Haptics (DRV2605L + LRA)
- VIN to 3V3, GND to GND, SDA, SCL as above.
- **EN:** if your breakout has an EN pin, tie it to VIN (as in [Diagram 3](img/03-breadboard-layout.svg)), or wire D10 to EN (as in Diagram 2). The firmware drives D10 HIGH and never pulls it LOW, so doing both is harmless but pointless. The Adafruit board's pinout page lists no EN pin, so there is nothing to wire and D10 stays free.
- The Adafruit board has 10 kΩ pull-ups on SDA and SCL to its VIN.
- LRA to OUT+ and OUT-. It has no polarity.
- Stick the LRA to the base of the pod so it presses on the skin.
- **Risk to test (Stage 4):** the XIAO's 3V3 pin may sag during a buzz. If it does, power the DRV2605L from the battery rail (BAT+ after the switch) and **remove the I²C pull-ups from that breakout**, because pull-ups tied to 4.2 V would exceed what the nRF52840 pins tolerate.

### 2.5 OLED
VCC to 3V3, GND to GND, SDA, SCL. **Pin order differs between modules** (GND, VCC, SCL, SDA is common, but VCC, GND, SCL, SDA exists too). Read the silkscreen: reversing VCC and GND can destroy the screen. If `scan` shows `0x3D` instead of `0x3C`, change `OLED_ADDR` in [pins.h](../firmware/src/hal/pins.h).

### 2.6 Battery, switch and fuel gauge
```
LiPo + ──► slide switch ──┬──► XIAO BAT+ pad
                          └──► MAX17048 battery input (BAT)
LiPo − ───────────────────┬──► XIAO BAT− pad
                          └──► (gauge GND already on the GND rail)
```
- The gauge must see the cell voltage directly, so its battery input goes on the **same node** as XIAO BAT+. Breakouts name this pin differently (BAT, CELL, VBAT): check yours.
- **With the Adafruit MAX17048 board** there is a simpler way that keeps the gauge on the cell. Its two JST-PH ports are equivalent: plug the LiPo into one, and take the load from the other port (or from the Bat pin, which outputs the battery voltage) through the slide switch to XIAO BAT+. The gauge then sits ahead of the switch, in series with the charge path. Diagrams 2 and 3 draw the generic "BAT pin" version; the two are electrically equivalent for charging (still only with the switch ON).
- **A gauge may not answer without a battery.** One retailer summary of the Adafruit guide says the MAX17048 is powered by the connected battery, while the pinout page says VIN accepts 3 to 5 V. Test it: if `scan` misses `0x36` on USB alone but finds it once the battery is connected, that is why.
- **Charging only works with the switch ON.** The switch sits between the cell and the XIAO's charger.
- **Bench with no battery.** If the gauge is fitted but no battery is, it reads about 0%. The firmware now ignores low-battery warnings and deep sleep while USB is plugged in, so the glove will not power itself off during bench work. The OLED will still show 0% and `USB`; that is expected until Stage 5.

---

## 3. Breadboard layout ([Diagram 3](img/03-breadboard-layout.svg))

**Board A** is the 830-point board. **Board B** is the mini board that stands in for the glove.

How to read the board: the two rows of the XIAO are 0.6 in apart. Put the XIAO with one pin row in the row **next to the centre gap** and the other row **four holes from the gap on the other side**. Columns used here are counted from the left; with USB-C pointing left:

- upper row, left to right: `5V GND 3V3 D10 D9 D8 D7` in columns 4 to 10
- lower row, left to right: `D0 D1 D2 D3 D4 D5 D6` in columns 4 to 10

Rails: top red = 3V3, top blue = GND, bottom blue = SDA, bottom yellow = SCL. Many boards split the rails in the middle: check each rail with the continuity beep and add a jumper if it is split.

### Board A wire list

| # | From | To | Colour | Stage |
|---|---|---|---|---|
| 1 | XIAO GND (col 5, upper) | top GND rail | black | 1 |
| 2 | XIAO 3V3 (col 6, upper) | top 3V3 rail | red | 1 |
| 3 to 7 | D0 (col 4), D1 (5), D2 (6), D3 (7), D6 (10), lower side | cols 22, 20, 18, 16, 14, lower side | green | 2 |
| 8 to 12 | 1 kΩ resistors across the centre gap in cols 22, 20, 18, 16, 14 | | | 2 |
| 13 to 17 | upper hole of cols 22, 20, 18, 16, 14 | Board B, same columns, lower holes | green | 2 |
| 18 | Board A GND rail (col 26) | Board B GND rail | black | 2 |
| 19 | XIAO D4 (col 8, lower) | bottom SDA rail | blue | 3 |
| 20 | XIAO D5 (col 9, lower) | bottom SCL rail | yellow | 3 |
| 21 to 24 | OLED GND, VCC, SCL, SDA | top GND, top 3V3, bottom SCL, bottom SDA | black, red, yellow, blue | 3 |
| 25 to 28 | DRV2605L VIN, GND, SDA, SCL | top 3V3, top GND, bottom SDA, bottom SCL | red, black, blue, yellow | 4 |
| 29 | DRV2605L EN | DRV2605L VIN (short link) | orange | 4 |
| 30, 31 | DRV2605L OUT+, OUT- | LRA | purple | 4 |
| 32 to 35 | MAX17048 VIN, GND, SDA, SCL | top 3V3, top GND, bottom SDA, bottom SCL | red, black, blue, yellow | 5 |
| 36 | MAX17048 BAT | LiPo + after the switch | orange / red | 5 |

### Board B (the glove stand-in)
Each of the five columns holds one button straddling the centre gap. The incoming lead lands on the **lower** half; the **upper** half is wired to the GND rail. Pressing the button joins the line to ground, exactly as a patch touching the thumb patch does.

| Button | Column | XIAO pin | Stands for | Result |
|---|---|---|---|---|
| B1 | 22 | D0 | thumb + index | left click / drag |
| B2 | 20 | D1 | index side + middle side | clutch: cursor follows the hand |
| B3 | 18 | D2 | thumb + middle | right click |
| B4 | 16 | D3 | thumb + ring | scroll / zoom / slide |
| B5 | 14 | D6 | thumb + pinky | tap: next mode, hold: voice |

---

## 4. Stages

Setup for all stages (Git Bash, from the repo root):
```
export PLATFORMIO_CORE_DIR="$PWD/.venv/platformio"
cd firmware
../.venv/Scripts/pio run -e xiao_ble_sense -t upload     # flash
../.venv/Scripts/pio device monitor                      # serial, 115200
```
If upload cannot find the board, double-tap the small reset button next to the USB-C port, then upload again. *(verify on your board)*

### Stage 0: prep, no power
1. Solder male headers on the XIAO (long side down, for the breadboard) and on every breakout.
2. Meter the LiPo plug: which wire is + and which is -. Compare with the XIAO BAT+/BAT- pads. If they are opposite, swap the two wires in the plug **before** anything is connected.
3. On the PC: `cmake -S firmware -B build && cmake --build build && ctest --test-dir build`, and `pio run`.

**Gate:** firmware builds; 13/13 simulator tests pass.

### Stage 1: XIAO alone on USB
**Add:** nothing. Plug the XIAO into Board A as in Diagram 3 and connect USB-C. Wire only the GND and 3V3 jumpers (wires 1 and 2).

**Test:**
1. Open the serial monitor. Expect one line:
   `Aero Mouse v1: IMU ok, fuel gauge voltage lookup, haptics MISSING, screen none`
   (the last three read like that because those parts are not wired yet).
2. Windows: Settings → Bluetooth & devices → Add device → Bluetooth → **Aero Mouse**. After pairing the board gives a soft bump only once a DRV2605L is fitted, so you will not feel it yet.
3. Press the reset button. It should reconnect on its own within a few seconds.
4. Type `imu`. For 8 seconds it prints a line five times a second:
   `raw accel 0.01 -0.02 1.00 g | roll 0.4 deg  yaw 0.0  pitch 0.0 dps`

**Setting the IMU axes** (do it again on the hand in Stage 8). The device frame is: **+x** toward the fingertips, **+y** toward the thumb, **+z** out of the back of the hand. The accelerometer reads +1 g on whichever axis points up.
1. Lay the board flat, component side up, USB-C toward you (as on the hand, USB-C to the wrist). The raw axis that reads **+1** is device **z**.
2. Stand it on its far end (the end away from USB-C pointing up). The raw axis reading **+1** is device **x**.
3. Stand it on the side that will face the thumb. The raw axis reading **+1** is device **y**.
4. In [pins.h](../firmware/src/hal/pins.h) set `kImuAxis[x,y,z]` to those raw axis numbers (0, 1, 2) and `kImuSign` to +1, or -1 if the reading was -1. The three signs together with the axis order must describe a proper rotation; if you flipped one axis, flip another with it.
5. Verify with the gyro in `imu`: dipping the fingertips gives **positive pitch**; swinging them toward the thumb gives **positive yaw**; lying flat gives **roll near 0**.

**Gate:** startup line prints; pairs and reconnects after reset; IMU ok.

| If | Then |
|---|---|
| No serial port appears | charge-only cable, or double-tap reset |
| `IMU MISSING` | the board's internal IMU did not start: re-seat USB, re-flash |
| Does not pair, or an old entry blocks it | remove the device in Windows Bluetooth settings and pair again |

### Stage 2: contact simulator (Board B)
**Add:** the five 1 kΩ resistors and jumpers (wires 3 to 17), Board B, five buttons, the GND link (wire 18).

**Test:** type `pads`. For 30 seconds it prints a line whenever the contacts change:
```
pads: none touching
pads: index(D0)
pads: index-side(D1)
```
Press each button in turn.
- B1 (left click): Windows registers a click. Hold it for 300 ms or more, then move: a drag.
- B2 (clutch): hold it and turn the XIAO to the left: the cursor moves left. Let go: it stops at once. Hold it with the board still: the cursor must not creep.
- B3: right click. B5 tap: mode changes (the OLED will show it in Stage 3). B4 (ring): in scroll mode hold it and tilt the board: the page scrolls.
- Tap one button very fast many times: each tap should be one click, never two.

**Gate:** each button appears on its own line in `pads`; the cursor stops when the clutch is released.

| If | Then |
|---|---|
| A button never shows | wrong column, or the upper strip is not on the GND rail: check with the beep |
| Two buttons show together | two lines share a strip: re-check which hole each lead is in |
| Pad reads "touching" with nothing pressed | a line is shorted to GND: check the resistor and jumper |
| Cursor goes the wrong way | IMU axes (Stage 1) |

### Stage 3: OLED
**Add:** the OLED with wires 21 to 24, and the SDA/SCL wires from the XIAO (19, 20).

**Test:** type `scan`:
```
I2C scan (external bus D4/D5):
  0x3C  SSD1306 OLED
  (IMU on the internal bus: ok)
```
The screen lights at power-up, shows the mode and `NO LINK` or `READY`, and turns off after 8 seconds. Press a button: it lights again. The percentage reads `--%` or a meaningless number until the battery is connected: ignore it.

**Gate:** `0x3C` found; screen shows the mode; the cursor does not stutter when the screen redraws (redraws are skipped while you steer).

| If | Then |
|---|---|
| `nothing answered` | SDA and SCL swapped, no power, or a bad rail |
| Screen blank but `0x3C` found | contrast too low, or rotation: try `-DAERO_OLED_ROTATION=2` |
| `0x3D` found | change `OLED_ADDR` in pins.h |

### Stage 4: haptics
**Add:** DRV2605L with wires 25 to 29, and the LRA (30, 31). Stick the LRA to something solid.

**Test:** `scan` now also lists `0x5A DRV2605L haptic driver`. Then:
```
buzz 4      sharp click (button press)
buzz 10     double click (right click)
buzz 7      soft bump (connect)
buzz 47     buzz (mode, low battery)
buzz 15     750 ms alert (about to sleep)
```
Press the buttons: each gesture should feel different.

**Supply check:** set the meter to DC volts on the 3V3 pin and use MIN hold if it has one. Fire `buzz 47` five times. The reading should stay above about **3.0 V** and the board must not reset (a reset closes and reopens the serial port). If it sags, use the battery rail as in section 2.4, or add a 100 to 470 µF capacitor across the DRV2605L supply.

The effect numbers come from the DRV2605L ROM table; confirm they feel right on your motor.

**Gate:** each event feels distinct; no reset or sag.

### Stage 5: fuel gauge and battery
**Add:** MAX17048 (wires 32 to 35), then the battery.

**Order:**
1. Slide switch OFF. Check the LiPo voltage with the meter: 3.0 to 4.2 V. Below 3.0 V, do not use it.
2. Solder the battery leads to the XIAO BAT+ and BAT- pads (through the switch on +), and to the gauge's battery input (wire 36).
3. Check polarity again with the meter before the plug goes in.
4. Plug in, switch ON.

**Test:**
- `scan` lists `0x36 MAX17048 fuel gauge`.
- `batt`: `battery: 3.912 V, 71.3 % (MAX17048)`. Compare the voltage with the meter on the battery: within about 0.05 V.
- Windows: the device's battery percentage should appear next to "Aero Mouse" in Bluetooth settings. *(verify; Windows shows it for BLE devices that expose the Battery service.)*
- **Charging:** with the switch ON, plug USB. The XIAO's red charge LED should light *(per Seeed's docs, verify)*. Put the meter (mA range) in series with the battery + lead: expect roughly **100 mA minus the glove's own draw**. Well above 110 mA means the charge-current pin did not take effect; set `AERO_CHARGE_CURRENT_MA=50` in platformio.ini.
- **Run current:** unplug USB, meter in series with the battery. Typical is a few mA to about 15 mA *(est.)*. Above about 20 mA, something is wasting power (OLED left on, haptic driver idle current).
- **Low-battery buzz without waiting:** temporarily set `warn_pct_high = 99` in [config.h](../firmware/src/core/config.h), flash, unplug USB, and wait for the triple buzz. Put it back to 15 afterwards.

**Gate:** percentage within 5% of what the meter implies; Windows shows it; charge current about 100 mA.

| If | Then |
|---|---|
| `0x36` missing | the gauge needs the battery connected to power its battery side; check the BAT pin |
| `batt` says `voltage lookup` | gauge not found, so it is using the pin reading: check wiring |
| Percent looks a few % off at first | normal for a fuel gauge on a freshly connected cell; check it again after a charge |
| Switch OFF and USB plugged: not charging | expected, the switch is in the charge path |

### Stage 6: soak test
Run it connected for an hour doing normal things. Then:
- Reset the board: reconnects by itself.
- Unplug USB and leave it running on the battery for 10 minutes: it must keep working. (Deep sleep only happens at 2% or 3.3 V, so it is not part of this test.)
- Remove the device in Windows and pair it again once.
- Hold B1 and turn Windows Bluetooth off and on: no button stays stuck, and a button still held when the link returns does nothing until it is released.

**Gate:** no random disconnects; the link drop releases everything.

### Stage 7: build the pod
1. Lay the real XIAO, both breakouts, the connector, the slide switch and the LiPo on a sheet of paper ([Diagram 6](img/06-pod-stackup.svg)). **The Adafruit-size boards (25.7 x 20.3 mm and 25.8 x 17.8 mm) and a 42 mm LiPo do not fit the spec's 45 x 35 mm shell.** Plan about 58 x 44 mm and about 21 to 23 mm tall *(est.)* with them; smaller clones may fit a smaller shell. Measure your own parts before you print.
2. Move everything to one perfboard. Put the 1 kΩ + TVS parts next to the XIAO pins. Use a removable 8-pin connector for the seven glove leads (5 signals + 2 GND; one spare).
3. Strain relief: heat-shrink and a dab of hot glue where leads meet the connector.
4. Weigh the finished pod. Goal 45 g or less.
5. Repeat the checks: `scan` (three addresses), `pads` (touch each signal pin to GND with a jumper), `batt`, the buzz test.

**Gate:** same results as the breadboard; weight within the goal; nothing warm.

### Stage 8: glove electrodes
1. Cut seven patches of conductive fabric: five sensed fingertip pads (about 12 x 12 mm), two ground patches (thumb and middle side). Sew them on with conductive thread; run thin leads (30 AWG or finer, flexible silicone) flat along the fingers to the back of the hand.
2. **Meter each patch.** Resistance from the pod end of a lead to the patch: under about 50 Ω. Then press each sensed patch against its ground patch the way you will in use and read the resistance end to end: aim **under 1 kΩ**, and never above 4.5 kΩ (section 2.3).
3. Check leakage: with the glove dry, resistance from each lead to the thumb lead should read open.
4. Plug in the pod, wear the glove, run `pads`. Relaxed hand for a minute: it must print only `none touching`. If the clutch pair (index side and middle side) touches while relaxed, move the patches nearer the tips, or add a 1 to 2 mm foam spacer.
5. Pinch every combination: each should print on its own line. Flex the fingers 100 times and recheck.
6. Redo the IMU axis check from Stage 1 **on the hand**.
7. Tune gain and the clutch feel in [config.h](../firmware/src/core/config.h).

**Gate:** every pinch registers; no false clutch with a relaxed hand.

### Stage 9: final tests
Check each requirement from the spec on the real glove.

| ID | How to check on the glove |
|---|---|
| R1 | pairs without drivers; survives a reboot and a PC sleep |
| R2 | clutch open, hand still for 60 s: the cursor must not move |
| R3 | film the screen and glove at 240 fps: motion starts and stops with the contact |
| R4 | click while moving: the target does not shift |
| R5 | the firmware requests 7.5 to 15 ms; the PC chooses the final value (check with nRF Connect) |
| R6 | percentage visible in Windows |
| R7 | each event feels different |
| R8 | warnings at 15% and 5% (use the `warn_pct_high` trick for a shortcut), sleep at 2% or 3.3 V |
| R9 | time one full charge; the spec estimates 6 to 7 h at about 100 mA |
| R10 | weigh the pod: 45 g or less; no wires across the fingertips beyond the thin leads |
| R11 | turn Bluetooth off during a click: no button stays down |
| R12 | add up what you spent |

---

## 5. Multimeter cheat sheet

| Check | Mode | Expect | Meaning |
|---|---|---|---|
| Rail continuity (top and bottom) | beep | beeps end to end | if not, the rail is split in the middle |
| 3V3 to GND, power OFF | Ω | high, not near 0 | near 0 is a short |
| SDA to 3V3, power OFF | Ω | about 1.5 to 5 kΩ | pull-ups present |
| 3V3 pin, USB plugged | DC V | about 3.3 V | |
| LiPo | DC V | 3.0 to 4.2 V | below 3.0 V, do not use |
| Polarity | DC V | + on the red wire | match the XIAO pads |
| Pad pin, nothing touching | DC V | about 3.3 V | internal pull-up |
| Pad pin, contact closed | DC V | about 0.2 to 0.5 V | reads LOW |
| Patch to ground patch, pressed | Ω | under 1 kΩ (max 4.5 kΩ) | section 2.3 |
| Patch leakage, dry | Ω | open (above 33 kΩ) | |
| Charge current | mA in series | about 100 mA minus load | Stage 5 |
| Run current | mA in series | a few mA to about 15 mA *(est.)* | |

## 6. Serial commands (115200)

| Command | What it does |
|---|---|
| `batt` | voltage, percent and the source (MAX17048 or voltage lookup) |
| `imu` | 8 s of raw accelerometer, roll, yaw and pitch, five times a second |
| `scan` | lists every device on the external I²C bus, and whether the IMU is up |
| `pads` | 30 s of live contact changes |
| `buzz <1-123>` | plays one DRV2605L effect |
| `help` (or anything else) | lists the commands |

## 7. Troubleshooting

| Symptom | Likely cause | Fix |
|---|---|---|
| Pairs but the cursor never moves | clutch not held, or the first 0.5 s calibration still running | hold still at power-up; hold the clutch contact |
| Cursor creeps with the clutch held and the hand still | gyro bias not settled | keep still for half a second after power-up |
| Cursor moves the wrong way | IMU axis signs | redo the axis steps in Stage 1 |
| Cursor moves wrongly at some wrist angles | mapping is not a proper rotation | flip two axes together |
| Double clicks | contact bounce | press harder or enlarge the patch; raise `debounce_samples` |
| Windows shows an old or wrong device | cached HID descriptor | remove the device and pair again |
| Resets when it buzzes | 3V3 sag | battery rail for the haptic driver, or a 100 to 470 µF capacitor |
| Powers itself off on the bench | no battery and no USB | use USB on the bench, or connect the battery |
| `scan` finds nothing | SDA/SCL swapped, no power, split rail | check with the meter |
| Screen shows `NO LINK` after pairing | PC removed the device | pair again |
| Pod gets warm | a short, or the LiPo is being charged hard | unplug at once and meter the supply |

## 8. Final go / no-go

- [ ] `ctest` 13/13 and `pio run` clean
- [ ] `scan` shows 0x36, 0x3C and 0x5A on the pod
- [ ] every contact shows correctly in `pads`
- [ ] IMU axes verified on the hand
- [ ] battery percentage matches, Windows shows it
- [ ] charge current about 100 mA
- [ ] no resets when buzzing
- [ ] pod weighs 45 g or less
- [ ] 1 hour soak with no disconnects
- [ ] every requirement R1 to R12 checked
