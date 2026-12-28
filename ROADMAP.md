# ESP32 M25 remote control: roadmap
**Goal:** a standalone remote that covers what the vendor remote and app do, in its own enclosure.

Ordered by what blocks daily use, not by date. "Done" means it is in the firmware. "Proven on the chair" means it has also worked on real wheels with someone seated.

## Where it stands
The remote connects to both wheels and drives a real chair with the joystick. It is not ready for daily use, because the Bluetooth link drops too often while driving.

| Area | State |
|---|---|
| Driving with the joystick | proven on the chair |
| Bluetooth link | **unreliable, blocks everything else** |
| Safety functions | done, gaps listed below |
| Buttons, LEDs, buzzer | done |
| Settings and diagnostics over serial | done |
| Enclosure | printable drafts exist, final layout open |

## 1. A link that holds
Evidence from field logs, before the latest changes: 19 drops in 40 minutes armed or driving, 7 in 140 minutes connected but disarmed. 25 of 27 drops with a signal reading were at -80 dBm or worse. Two later ones happened at about -70 dBm, so weak signal may not explain all of them.

**In the firmware, effect on the drops not measured yet:**
- Full transmit power (+9 dBm)
- MTU requested on every new link, so frames are no longer cut on the first connection
- About 40% fewer messages while driving, pace adjustable with `sendrate`
- One sender per wheel, so a slow wheel no longer delays a stop for the other
- Both wheels stop when one leaves a command unconfirmed for 300 ms

**Open:**
- Measure drops, pauses and `confirm time` (shown by `wheels`) with these changes
- Find out whether the drops follow the side the remote is mounted on or the wheel
- Try a board with an external antenna (ESP32-WROOM-32U)
- Measure how long a wheel keeps moving after the last command it received. This decides how dangerous a lost link is, and how often the drive mode must be repeated.
- An absent wheel blocks each connection attempt for 30 s

**Done when:** a normal drive runs without drops, and a deliberately cut link stops the chair in a known time.

## 2. Safety gaps
- **Stuck or accidentally pushed stick:** the remote has no deadman button by design, so a deflected stick keeps driving until it is released or the E-stop is pressed. The 60 s idle disarm only runs while the stick is centered.
- **What the wheels stop on their own:** holding a wheel back is expected to end remote driving. Confirm it on the chair, and check that the remote notices.
- **Emergency stop:** the button sends its stop over Bluetooth and cannot reach a wheel without a link. Stop time on the chair is not measured.
- **Supervisor tests:** `tests/test_supervisor/` only covers enums, config defaults and the mapper hand-off. State changes, watchdogs, failsafe and the pause on a silent wheel need tests.
- **Auto-arm skips the assist level:** with `autoarm on`, the level is not sent to the wheels after connecting.
- **Weak signal:** it is logged, but neither blocks arming nor warns the user.

## 3. Enclosure
The main candidates are a modular stack and a tower on a channel mount (draft), see [`enclosure/`](enclosure/README.md). The joystick is an SMC30B, the buttons are 19 mm.

**Open:**
- Pick stack or tower
- Settle the button count: the firmware uses four (E-stop, hill-hold, assist, power), the tower has room for three
- Room and an opening for the external antenna, if it helps
- Choose the power supply. `ENABLE_BATTERY_MONITOR` is ready for a LiPo on GPIO 36, but off.

## 4. Everyday use
- Show the wheel battery on the LED. The LED is wired to the remote's own battery reading, which is off by default. A low wheel battery already limits the speed and is logged.
- Signal the assist level at boot with beeps. The LED already shows it.
- Trip distance with reset. The total distance is already read from the wheels.

## 5. Later
No work planned until the link and the safety gaps are settled.

- Cruise control
- Parking mode with a low speed limit
- Read and write the wheels' own drive profiles. `profiles.h` holds the data, nothing uses it yet.
- Web page for settings, and updates over WiFi. WiFi shares the radio with Bluetooth, so this must not run while driving.
- Wheel statistics, clock and memory access

## Done
**Driving**
- Differential drive with response curve, ramp, turn softening, deadzone, and separate limits for forward and reverse
- Feel presets, switchable by button and over serial
- Guided joystick calibration, stored across restarts, including swapped or inverted axes

**Safety**
- State machine with input and link watchdogs, failsafe and automatic reconnect
- Arming by button hold or stick gesture, only with a calibrated stick
- Driving only starts after the stick was centered, and disarms after 60 s idle

**Buttons and feedback**
- Assist level, hill-hold, power and E-stop buttons with LED and buzzer feedback
- Self-test for a freshly built remote

**Settings and diagnostics**
- Wheel credentials, assist level, drive feel and pin assignment stored across restarts
- Switch between both wheels and a single wheel without reflashing
- Battery, firmware version and distance read from the wheels
- Event log in flash for tests without a PC, Bluetooth traffic recorder, signal strength per wheel

## Related
- Setup and commands: [`README.md`](README.md)
- Changes per version: [`CHANGELOG.md`](CHANGELOG.md)
- Protocol: [`doc/m25-protocol.md`](doc/m25-protocol.md), [`doc/ble-cross-platform.md`](doc/ble-cross-platform.md)
- Python toolkit: [codeberg.org/roll2own/m5squared](https://codeberg.org/roll2own/m5squared)
