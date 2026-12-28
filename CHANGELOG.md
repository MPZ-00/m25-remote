# Changelog
The text for unreleased changes uses the writing rules of ASD-STE100 Simplified Technical English.

## Unreleased
### Before you update
**WARNING: DO THE FIRST TEST AT LOW SPEED IN A LARGE, CLEAR AREA. THE REMOTE CANNOT STOP A WHEEL THAT HAS NO BLUETOOTH LINK. THE E-STOP BUTTON USES THE SAME LINK.**

- The default pin for joystick Y is now GPIO 35. It was GPIO 33. If your joystick Y wire is on GPIO 33, do one of these steps:
  - Move the wire to GPIO 35.
  - Set `JOYSTICK_Y_PIN` to 33 in `device_config.h`.
- The remote keeps your stored settings when you install this version.

### Added
- **Pause for a silent wheel:** While you drive, each wheel must confirm each command in 300 ms. If a wheel does not, the remote sends a stop command to the two wheels. When the two wheels answer again for 500 ms, the remote starts to drive again. The stick must still be out of the center.
- **`sendrate <20-300>`:** Sets the time between drive commands in milliseconds. The default is 200. A larger value decreases the radio traffic. A smaller value gives a faster response.
- **`reverse <0.1-1>`:** Sets the maximum reverse speed as a fraction of the forward speed.
- **`log mask <value>`:** Sets all log tags with one command.
- **Signal data:** The log shows the signal strength of each wheel. The `wheels` command also shows the time that each wheel uses to confirm a command.
- **Stick warning:** The log shows a warning if the remote is armed but the stick is not in the center.
- **Tower enclosure (draft):** This enclosure attaches to a metal channel on the wheelchair.

### Changed
- The remote transmits at +9 dBm, which is the maximum. The default was +3 dBm.
- The remote sends approximately 40% fewer messages while you drive.
- Each wheel has its own send task. A slow wheel does not delay a stop command for the other wheel.
- The remote connects faster. It does not stop its connection attempts after five failures.
- The remote uses the stored center position of the stick at start. The center check takes 300 ms. It was 5 s.
- The log gives the cause of a lost link in plain words.
- The walls of the modular enclosure are 4 mm thick. The modules are now 52 x 52 mm and do not fit modules from v0.2.0.

### Fixed
- The remote restarted when you reset the E-stop or when a link closed.
- The remote sent the last drive command again after you released the stick or after a wheel lost its link.
- The first connection to each wheel failed because the remote cut its messages short.
- The chair did not turn correctly in reverse at high stick positions.

### Known problems
- The Bluetooth link can stop while you drive. The effect of the changes in this version is not measured.
- If a wheel is off, each connection attempt takes 30 s.
- If `autoarm` is on, the remote does not send the assist level to the wheels after it connects.

## v0.2.0 (2026-11-12, pre-release)
See the [release notes](https://github.com/MPZ-00/m25-remote/releases/tag/v0.2.0).

## v0.1.0 (2026-07-23)
First tagged version. See the [list of commits](https://github.com/MPZ-00/m25-remote/commits/v0.1.0).
