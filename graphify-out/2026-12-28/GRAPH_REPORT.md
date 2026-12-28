# Graph Report - m25-remote  (2026-12-28)

## Corpus Check
- 97 files · ~245,136 words
- Verdict: corpus is large enough that graph structure adds value.
- Unclassified: 80 file(s) not represented in the graph (top: .step 32, .stl 21, .ino 9)

## Summary
- 3724 nodes · 6541 edges · 227 communities (140 shown, 87 thin omitted)
- Extraction: 88% EXTRACTED · 12% INFERRED · 0% AMBIGUOUS · INFERRED: 814 edges (avg confidence: 0.85)
- Token cost: 0 input · 0 output

## Graph Freshness
- Built from commit: `1bc93f0a`
- Run `git rev-parse HEAD` and compare to check if the graph is stale.
- Run `graphify update .` after code changes (no API cost).

## Community Hubs (Navigation)
- m25_ble.cpp
- transport_ble.h
- transport_rfcomm.h
- Safety Supervisor State
- handleSerialCommand
- CLAUDE.md
- BLE Diagnostics and Tx Stats
- command_handler.h
- Mapper
- three.module.min.js
- Supervisor
- generate_constants.py
- PmAnswer
- Cross-Platform BLE Communication
- Supervisor Watchdog Handlers
- test_base.h
- m25_wheel_rfcomm/nvs_config.h
- BLE Command Stats Struct
- as
- enclosure.py
- ti
- m25_ble.h
- Serial Profile Commands
- sendJoystickData
- state.h
- M25 Protocol Response Header
- LogTag
- run
- selftest.h
- m25_protocol.h
- _wheelActive
- BLE Record Entry Struct
- transport_ble.h
- BLE Client Disconnect Callbacks
- RFCOMM Env Loader Script
- LinkDiag
- Log Tag Info Struct
- gh
- Legacy System State Bridge
- Joystick Calibration Persistence
- _notifyCallback
- _connectWheel
- mirror-to-6static.yml
- ei
- WiFi Joystick Config (Archived)
- Fancy Light Module
- Env Example File
- Logger Module
- PlatformIO Build Config
- Local Upload Port Settings
- Remote control redesign — no-deadman, 3-button, integrated-LED version
- Vehicle State Concept
- ui
- README Hardware Description
- Logger
- Roadmap Enclosure Phase
- led.h
- .pollTelemetry
- DriveFeelPreset
- ii
- Remote control redesign — no-deadman, 3-button, integrated-LED version
- enclosure.py
- _m25Encrypt
- _BleRxPacket
- analyze_log.py
- ble_rx_queue_waiting
- NICE-TO-HAVE Features (Post-MVP)
- Client Questions for Feedback Session
- Universal Design Elements
- Communication Requirements
- xh
- PinFn
- ou
- Technical Specifications
- Design Process & Client Iteration
- Components
- Remote Control Battery
- xa
- .clone
- config.h
- Summary Checklist
- References
- Testing Protocol
- DriveFeelPreset
- enclosure-site.yml
- n
- cs
- nr
- JOYSTICK_SETUP.md guide
- sidebox.py
- ts
- lh
- kr
- e
- cr
- serial_commands.h
- jp
- .parseObject
- Yp
- np
- oi
- xd
- eu
- app.js
- co
- .constructor
- yr
- ch
- la
- xr
- lr
- bd
- bi
- supervisor.cpp
- hm
- vl
- arduino
- .copy
- ou
- kd
- _p
- zp
- cadquery
- ya
- ic
- tr
- led_control.h
- _h
- ta
- bt
- .parse
- .setIndex
- .constructor
- PinMap
- .updateWorldMatrix
- ESP32 Arduino Tests
- rbox
- .copy
- Kn
- ld
- bl
- ta
- vp
- compare_tx_spp.py
- jl
- es
- fp
- build.py
- .constructor
- ec
- mu
- pm
- yl
- buzzer.h
- generate_tests.py
- device_config.h
- supervisor.h/.cpp
- eventlog.h
- jc
- _MotorCmd
- wi
- fc
- ua
- Modular remote enclosure
- onTouchMove
- ap
- .toJSON
- .subVectors
- button.h
- tu
- od
- jn
- jn
- _s
- Hn
- .constructor
- nm
- ra
- OrbitControls
- profiles.h
- lm
- .raycast
- up
- yh
- zh
- m25_wheel_rfcomm/load_env.py
- tests/README.md
- xs
- fu
- Architecture
- OrbitControls.js
- getSecondPointerPosition
- .parse
- hp
- im
- bleIsConnected
- Usage Examples
- Three Usage Patterns
- dh
- _BleRxCB
- zl
- qh
- m25_ble.h/.cpp
- ai
- jh
- PinFnInfo
- Benefits
- bc
- Enclosure preview site
- .getHex
- dp
- qp
- M25DisconnectCallback
- _ScCalStep
- xp

## God Nodes (most connected - your core abstractions)
1. `Supervisor` - 94 edges
2. `_scDispatch()` - 91 edges
3. `ti` - 90 edges
4. `ui` - 76 edges
5. `ei` - 73 edges
6. `Logger` - 54 edges
7. `cs` - 54 edges
8. `cr` - 49 edges
9. `nr` - 48 edges
10. `ii()` - 40 edges

## Surprising Connections (you probably didn't know these)
- `wifi_joystick README` --references--> `fake_wheel README`  [AMBIGUOUS]
  archive/wifi_joystick/README.md → fake_wheel/README.md
- `Print settings (X1C, PETG)` --references--> `module_btn1()`  [INFERRED]
  enclosure/README.md → enclosure/enclosure.py
- `Parts` --references--> `module_top_smc30()`  [INFERRED]
  enclosure/README.md → enclosure/enclosure.py
- `Print settings (X1C, PETG)` --references--> `module_top_smc30()`  [INFERRED]
  enclosure/README.md → enclosure/enclosure.py
- `Print settings (X1C, PETG)` --references--> `module_bottom()`  [INFERRED]
  enclosure/README.md → enclosure/enclosure.py

## Import Cycles
- None detected.

## Hyperedges (group relationships)
- **BLE Dual-Core Threading Model** — claude_core0, claude_core1, claude_blestartmotortask, claude_blelastmotorwriteok, claude_supervisor, claude_remote_control_ino [EXTRACTED 1.00]
- **Configuration Priority Chain** — claude_nvs_config_h, claude_load_env_py, claude_device_config_h, claude_config_show [EXTRACTED 1.00]
- **Joystick to Motor Data Flow** — joystick, claude_controlstate, claude_mapper, claude_commandframe, claude_supervisor, claude_m25_ble, claude_m25_wheels [EXTRACTED 1.00]
- **device_config.h Feature Flags** — claude_wheel_mode, claude_no_joystick, claude_no_deadman_hardware, claude_enable_battery_monitor, claude_enable_idle_watchdog, claude_auto_arm_on_connect, claude_device_config_h [EXTRACTED 1.00]
- **Safety-Critical Code and Tests** — claude_mapper, claude_supervisor, claude_test_mapper, claude_test_supervisor, claude_logforced [EXTRACTED 1.00]
- **Supervisor State Machine** — claude_supervisorstate, claude_systemstate, claude_onsupervisorstatechange [EXTRACTED 1.00]
- **M25 Remote Control Protocol Command Mapping** — doc_m25_protocol, doc_remote_control_design, doc_esp32_remote_design_spec [INFERRED 0.80]

## Communities (227 total, 87 thin omitted)

### Community 0 - "m25_ble.cpp"
Cohesion: 0.05
Nodes (47): _addDelimiters(), _applyTxPower(), bleConnect(), bleFullReset(), bleGetLastNotifyMs(), bleGetMotorStopLogEnabled(), bleGetMotorStopLogEvery(), bleGetWheelMode() (+39 more)

### Community 1 - "transport_ble.h"
Cohesion: 0.15
Nodes (16): buzzer_beep(), buzzer_disable(), buzzer_enable(), buzzer_is_enabled(), buzzer_speed_tone(), buzzer_stop(), buzzer_test(), buzzer_tone() (+8 more)

### Community 2 - "transport_rfcomm.h"
Cohesion: 0.13
Nodes (10): rfcomm_check_events(), _rfcomm_drain(), _rfcomm_drop_until_header(), rfcomm_on_connect(), rfcomm_on_disconnect(), rfcomm_poll(), rfcomm_server_channel(), rfcomm_server_channel_known() (+2 more)

### Community 3 - "Safety Supervisor State"
Cohesion: 0.05
Nodes (38): 2.1 Battery monitoring (partial), 2.2 Firmware version ✅, 2.3 Button-based UI (partial), 2.4 Settings persistence ✅, 2.5 Serial REPL ✅, 2.6 NVS: joystick calibration ⏳, 2.7 Boot assist level feedback ⏳, 3.1 Runtime WHEEL_MODE switching (+30 more)

### Community 4 - "handleSerialCommand"
Cohesion: 0.09
Nodes (21): connectToBLE(), connectToWheel(), disconnectBLE(), MyAdvertisedDeviceCallbacks, MyClientCallback, startWheelScan(), encryptPacket(), normalizeJoystickAxis() (+13 more)

### Community 5 - "CLAUDE.md"
Cohesion: 0.15
Nodes (11): Build & Flash, Code Generators, Commands, Credentials, Feature flags (`device_config.h`), GRAPH_REPORT.md, graphify, graphify-out/wiki/index.md (+3 more)

### Community 6 - "BLE Diagnostics and Tx Stats"
Cohesion: 0.09
Nodes (28): bleWheelModeName(), nvsClearAll(), nvsCredFallbackName(), _nvsEnvFallbackActive(), _nvsFallbackKey(), _nvsFallbackMac(), nvsLoadActiveSource(), nvsLoadAssistLevel() (+20 more)

### Community 7 - "command_handler.h"
Cohesion: 0.08
Nodes (15): playBeep(), playTone(), testBuzzers(), DebugFlagInfo, description, mask, name, handleSerialCommand() (+7 more)

### Community 8 - "Mapper"
Cohesion: 0.12
Nodes (8): Mapper, _config, _hasLastCommand, _lastCommand, _lastTime, _lowBatteryLimit, ROADMAP Phase 1: Core safety (done), Supervisor::Supervisor()

### Community 9 - "three.module.min.js"
Cohesion: 0.02
Nodes (83): _a, aa, ac, ar, bh, bind(), bp, br (+75 more)

### Community 10 - "Supervisor"
Cohesion: 0.03
Nodes (42): StateCallback, Supervisor, _activateHoldStartMs, _armedEntryMs, _armInhibit, _autoArm, _callbackCount, _config (+34 more)

### Community 11 - "generate_constants.py"
Cohesion: 0.18
Nodes (6): M25 Remote Firmware Repo, m5squared Python Protocol Toolkit, generate_constants_header(), main(), generate_profiles_header(), main()

### Community 12 - "PmAnswer"
Cohesion: 0.17
Nodes (12): PmAnswer, PM_CANCEL, PM_NO, PM_NONE, PM_SKIP, PM_YES, _pmAskOutput(), PmDrive (+4 more)

### Community 13 - "Cross-Platform BLE Communication"
Cohesion: 0.10
Nodes (21): Architecture, Command-Line Interface, Connection timeout, Cross-Platform BLE Communication, Debugging, Dependencies, Encryption, Encryption errors (+13 more)

### Community 14 - "Supervisor Watchdog Handlers"
Cohesion: 0.06
Nodes (36): 1. BLE Connection (ESP32), 1. Install Esptool, 1. Install PlatformIO, 2. Create Project, 2. Download MicroPython Firmware, 2. Input Handling, 3. Configure platformio.ini, 3. Erase Flash (+28 more)

### Community 15 - "test_base.h"
Cohesion: 0.18
Nodes (12): buzzFailure(), buzzSuccess(), buzzTestEnd(), buzzTestStart(), displayTestStatus(), ledErrorOff(), ledErrorOn(), ledStatusOff() (+4 more)

### Community 16 - "m25_wheel_rfcomm/nvs_config.h"
Cohesion: 0.23
Nodes (11): _cli_handle_config(), wheelcfg_clear(), wheelcfg_compiled_default_side(), wheelcfg_fill_runtime(), wheelcfg_is_valid_side(), wheelcfg_load(), wheelcfg_load_side(), wheelcfg_print() (+3 more)

### Community 17 - "BLE Command Stats Struct"
Cohesion: 0.13
Nodes (15): TxStats, assistLevel, driveMode, driveModeWriteFail, other, readCruise, readFw, readSoc (+7 more)

### Community 19 - "enclosure.py"
Cohesion: 0.10
Nodes (42): ADC1, ADC2, joystickApplyFullRangeCalibration(), joystickDirectionLabel(), joystickExpectedCenterX(), joystickExpectedCenterY(), joystickGetDeadzonePct(), joystickHasRangeCalibration() (+34 more)

### Community 21 - "m25_ble.h"
Cohesion: 0.06
Nodes (27): BleRecordEntry, data, direction, ms, rawLen, wheel, _isAck(), _isNack() (+19 more)

### Community 22 - "Serial Profile Commands"
Cohesion: 0.06
Nodes (35): 1. Install Required Libraries, 2. Set Partition Scheme, 3. Configure Device, 3. Connect from Phone, 4. Upload Sketch, Add Multiple Joysticks, Adjust Control Sensitivity, Advanced Usagetly: (+27 more)

### Community 23 - "sendJoystickData"
Cohesion: 0.31
Nodes (4): e(), resetStick(), sendJoystickData(), updateStickPosition()

### Community 24 - "state.h"
Cohesion: 0.18
Nodes (10): command_apply(), safety_battery_interval(), safety_battery_tick(), safety_cmd_timeout(), state_apply_timeout(), state_cmd_timed_out(), state_drain_battery(), state_init() (+2 more)

### Community 25 - "M25 Protocol Response Header"
Cohesion: 0.08
Nodes (24): 1. `generate_constants.py`, 2. `generate_profiles.py`, 3. `generate_tests.py`, Adding New Generators, After Core Algorithm Changes, After Profile Changes, After Protocol Changes, C++ code doesn't match Python behavior (+16 more)

### Community 26 - "LogTag"
Cohesion: 0.09
Nodes (22): LogTag, TAG_ALL, TAG_AUTH, TAG_BLE, TAG_BOOT, TAG_BUTTON, TAG_BUZZER, TAG_CMD (+14 more)

### Community 27 - "run"
Cohesion: 0.07
Nodes (35): bleDisconnect(), bleResetWheel(), bleSetMac(), _closeForSend(), _getWheels(), _transportClearLinkState(), _transportDisconnectLink(), _transportHasOpenLink() (+27 more)

### Community 28 - "selftest.h"
Cohesion: 0.22
Nodes (20): buttonsTick(), buzzerPlay(), buzzerTick(), ledPin(), SelfTestResult, SELFTEST_FAIL, SELFTEST_PARTIAL, SELFTEST_PASS (+12 more)

### Community 29 - "m25_protocol.h"
Cohesion: 0.22
Nodes (6): calculateCRC16(), fake_wheel README, Fake M25 Wheel Simulator, Features, Setup, Troubleshooting

### Community 30 - "_wheelActive"
Cohesion: 0.17
Nodes (14): crypto_cbc_decrypt(), crypto_cbc_encrypt(), crypto_ecb_decrypt(), crypto_ecb_encrypt(), crypto_generate_iv(), packet_decode(), packet_encode_ack(), packet_encode_response() (+6 more)

### Community 31 - "BLE Record Entry Struct"
Cohesion: 0.11
Nodes (18): Best Practices, BLE Notifications - How It Works, BLE Technical Details, CCCD (Client Characteristic Configuration Descriptor), Common Issues, Data corruption, GATT Characteristics, M25 Wheelchair Specifications (+10 more)

### Community 32 - "transport_ble.h"
Cohesion: 0.10
Nodes (8): ble_check_events(), ble_on_connect(), ble_on_disconnect(), ble_rx_queue_waiting(), _BleRxPacket, data, len, _BleServerCB

### Community 33 - "BLE Client Disconnect Callbacks"
Cohesion: 0.11
Nodes (17): ADC reads only 0 or 4095- **Cause:** Voltage divider not connected properly, Code Files Modified, Code Files Modified, [device_config.h](device_config.h), [device_config.h](device_config.h)Added pin definitions and ADC configuration:, IMPORTANT: Voltage Divider Setup, Joystick values always at extremes- **Cause:** Voltage divider gives wrong ratio (likely missing resistor), Next Steps (+9 more)

### Community 34 - "RFCOMM Env Loader Script"
Cohesion: 0.12
Nodes (16): `async connect(address: str = None, timeout: int = 10) -> bool`, `async connect_async(timeout: int = 10) -> bool`, `async disconnect()`, `async disconnect_async()`, `async receive_packet(timeout: int = 5) -> Optional[bytes]`, `async scan(duration: int = 10, filter_m25: bool = False) -> List[Tuple[str, str]]`, `async send_async(encrypted_data: bytes) -> bool`, `async send_packet(data: bytes) -> bool` (+8 more)

### Community 35 - "LinkDiag"
Cohesion: 0.12
Nodes (15): blePrintWheelDetails(), _connectFailStr(), _gattcDiagHandler(), LinkDiag, bda, interval, lastRxMs, openStatus (+7 more)

### Community 36 - "Log Tag Info Struct"
Cohesion: 0.12
Nodes (16): APP_MGMT (0x01), BATT_MGMT (0x02), Byte Stuffing, CRC-16, Decrypting a Packet, Encrypting a Packet, Key Derivation (The Fun Part), M25 Protocol Documentation (+8 more)

### Community 38 - "Legacy System State Bridge"
Cohesion: 0.67
Nodes (3): onSupervisorStateChange callback, SupervisorState, SystemState (legacy)

### Community 39 - "Joystick Calibration Persistence"
Cohesion: 0.14
Nodes (13): 1. Configure `config.h`, 2. Set upload port in `platformio.ini`, 3. Build and upload, 4. Set wheel side once, 5. Connect from Python, Debug flags, Enabling BLE alongside RFCOMM, File structure (+5 more)

### Community 40 - "_notifyCallback"
Cohesion: 0.12
Nodes (13): ArmGesture, _phase, _sinceMs, ArmGestureEvent, ARM_GESTURE_DONE, ARM_GESTURE_NONE, ARM_GESTURE_STEP, Phase (+5 more)

### Community 41 - "_connectWheel"
Cohesion: 0.19
Nodes (11): data/index.html web joystick UI, wifi_joystick README, ESP32 MicroPython BLE Prototype (ubluetooth-based), M25 Encrypted Packet Format (AES-128-CBC + CRC-16 + byte stuffing), m5squared Python Protocol Toolkit, Watchdog / Timeout Safety Mechanism, Characteristic Discovery, Naming Convention (+3 more)

### Community 42 - "mirror-to-6static.yml"
Cohesion: 0.11
Nodes (4): _audit(), run(), _audit(), run()

### Community 44 - "WiFi Joystick Config (Archived)"
Cohesion: 0.18
Nodes (11): Deadman Switch Implementation, Ergonomic Design Considerations, Form Factor Options, Grip and Handling (Option A Details), Joystick Control, Option 1: Joystick Integrated Button, Option 2: Capacitive Touch Strip (RECOMMENDED), Option A: Handheld Grip Device (+3 more)

### Community 45 - "Fancy Light Module"
Cohesion: 0.18
Nodes (11): Advanced Features, Design Philosophy, Ergonomic Layout, Future Enhancements, License, Overview, Potential Additions, Priority-Based Access (+3 more)

### Community 50 - "Remote control redesign — no-deadman, 3-button, integrated-LED version"
Cohesion: 0.17
Nodes (11): jobs, mirror, runs-on, steps, name, on, push, workflow_dispatch (+3 more)

### Community 53 - "README Hardware Description"
Cohesion: 0.15
Nodes (12): 1. Credentials, 2. Build & Flash, 3. Serial interface, Configuration, Hardware, m25-remote, Quick Start, Related (+4 more)

### Community 55 - "Logger"
Cohesion: 0.10
Nodes (18): _eventLogSink(), joystickInit(), filename(), Logger, _level, _sink, _sinkLevel, _tagMask (+10 more)

### Community 58 - "led.h"
Cohesion: 0.22
Nodes (9): ESP32 One-Handed Remote Control - Design Specification, Leverage Existing m5squared Codebase, New Files to Create, Non-Negotiable Safety Rules, Project Overview, Reference Documentation Links, Repository Integration, Safety Critical Requirements (+1 more)

### Community 59 - ".pollTelemetry"
Cohesion: 0.22
Nodes (9): 1. Assist Level Selector, 2. Hill Hold Toggle, 3. Emergency Stop, 4. Drive Profile Selector, 5. Cruise Control Toggle, 6. Power/Wake Button, Essential Switches, Primary Controls (+1 more)

### Community 60 - "DriveFeelPreset"
Cohesion: 0.22
Nodes (9): 1. Battery Level Indicator, 2. Connection Status, 3. Assist Level Indicators, 4. Hill Hold Status, 5. Cruise Control Status, 6. Small OLED/LCD Screen (128x64 or similar), Essential Indicators, Optional Display (+1 more)

### Community 61 - "ii"
Cohesion: 0.08
Nodes (3): ii(), wa, o()

### Community 62 - "Remote control redesign — no-deadman, 3-button, integrated-LED version"
Cohesion: 0.22
Nodes (8): Buttons, Context, Goals, LEDs, Non-goals (for this version), Open questions, Pinout summary (for enclosure/wiring handoff), Remote control redesign — no-deadman, 3-button, integrated-LED version

### Community 63 - "enclosure.py"
Cohesion: 0.11
Nodes (24): button_dummy(), make(), button_hole(), _bx(), esp_dummy(), esp_sled(), main(), module_bottom() (+16 more)

### Community 64 - "_m25Encrypt"
Cohesion: 0.29
Nodes (7): Development Roadmap, Milestone 1: ESP32 Basic Control (Week 1-2), Milestone 2: Bluetooth Integration (Week 2-3), Milestone 3: Safety Features (Week 3-4), Milestone 4: Full Control (Week 4-5), Milestone 5: Ergonomic Prototype (Week 5-6), Milestone 6: Refinement (Week 6+)

### Community 65 - "_BleRxPacket"
Cohesion: 0.29
Nodes (7): 1. Deadman Switch (Optional), 2. Timeout Protection, 3. Low Battery Warning, 4. Mode Indication, 5. Connection Loss Handling, Critical Safety Systems, Safety Features

### Community 66 - "analyze_log.py"
Cohesion: 0.29
Nodes (8): captures(), decode(), groups(), is_log_line(), main(), mask(), report_boot(), split_boots()

### Community 67 - "ble_rx_queue_waiting"
Cohesion: 0.33
Nodes (6): 1. Core Hardware Components, 2. Essential Controls (Physical Switches), 3. Essential Indicators (Visual Feedback), 4. Essential Safety Features, 5. Software Requirements (Python + MicroPython), MUST-HAVE Features (Essential for MVP)

### Community 68 - "NICE-TO-HAVE Features (Post-MVP)"
Cohesion: 0.33
Nodes (6): Additional Controls, Advanced Safety, Connectivity Enhancements, Display Enhancement, Enhanced Feedback, NICE-TO-HAVE Features (Post-MVP)

### Community 69 - "Client Questions for Feedback Session"
Cohesion: 0.33
Nodes (6): Additional Features, Client Questions for Feedback Session, Control Feel, Display vs. LEDs, Ergonomics, Safety Preferences

### Community 70 - "Universal Design Elements"
Cohesion: 0.33
Nodes (6): 1. Tactile Markers, 2. Audible Feedback (Optional), 3. Visual Design, 4. Grip Design, Accessibility Features, Universal Design Elements

### Community 71 - "Communication Requirements"
Cohesion: 0.33
Nodes (6): Bluetooth Connection, Command Timing, Communication Requirements, Error Handling, Key Protocol Commands, Protocol Implementation

### Community 72 - "xh"
Cohesion: 0.07
Nodes (12): am(), bm, dd, fm, hh, rm, sm(), vs (+4 more)

### Community 73 - "PinFn"
Cohesion: 0.17
Nodes (12): PinFn, PF_BTN_ASSIST, PF_BTN_ESTOP, PF_BTN_HILL, PF_BTN_POWER, PF_BUZZER, PF_COUNT, PF_LED_ASSIST (+4 more)

### Community 74 - "ou"
Cohesion: 0.12
Nodes (5): ju, lu, ou, xu(), zu()

### Community 75 - "Technical Specifications"
Cohesion: 0.40
Nodes (5): Communication Protocol, ESP32 Module Requirements, GPIO Pin Assignment (Suggested), Power Budget (Rough Estimates), Technical Specifications

### Community 76 - "Design Process & Client Iteration"
Cohesion: 0.40
Nodes (5): Design Process & Client Iteration, Phase 1: Breadboard Prototype (Current Stage), Phase 2: Functional Mockup, Phase 3: Refined Prototype, Phase 4: Final Design

### Community 77 - "Components"
Cohesion: 0.40
Nodes (5): Components, Cost Estimation (DIY Build), Electronics, Housing, Manufacturing Considerations

### Community 78 - "Remote Control Battery"
Cohesion: 0.40
Nodes (5): Power Management, Power Saving, Power States, Remote Control Battery, Requirements

### Community 79 - "xa"
Cohesion: 0.16
Nodes (9): hl(), j(), K(), q(), W(), ma, va, xa() (+1 more)

### Community 82 - "Summary Checklist"
Cohesion: 0.50
Nodes (4): Design Questions for Client, Must-Have (MVP), Nice-to-Have (Post-MVP), Summary Checklist

### Community 83 - "References"
Cohesion: 0.50
Nodes (4): External References, References, Related Documentation, Source Code

### Community 84 - "Testing Protocol"
Cohesion: 0.50
Nodes (4): Field Testing, Pre-Use Testing, Safety Testing, Testing Protocol

### Community 85 - "DriveFeelPreset"
Cohesion: 0.33
Nodes (6): DriveFeelPreset, curve, maxSpeedNormal, name, rampRate, turnReduction

### Community 86 - "enclosure-site.yml"
Cohesion: 0.05
Nodes (37): runs-on, steps, concurrency, cancel-in-progress, group, environment, needs, runs-on (+29 more)

### Community 87 - "n"
Cohesion: 0.08
Nodes (12): el(), s(), B(), H(), O(), P(), V(), z() (+4 more)

### Community 88 - "cs"
Cohesion: 0.06
Nodes (8): cs, ds, fs, gs, hs, ms, ps, us

### Community 93 - "sidebox.py"
Cohesion: 0.14
Nodes (24): x_cyl(), channel(), channel_beside(), check(), core(), dummies(), floor(), main() (+16 more)

### Community 94 - "ts"
Cohesion: 0.08
Nodes (7): cd, fl, id, mh, rc, ts, ud

### Community 96 - "kr"
Cohesion: 0.09
Nodes (4): gi(), kr, qn(), Yn()

### Community 97 - "e"
Cohesion: 0.09
Nodes (12): t(), e, hd, n(), c(), l(), o(), mp (+4 more)

### Community 99 - "serial_commands.h"
Cohesion: 0.07
Nodes (36): bleGetAutoReconnect(), bleGetDistanceKm(), bleGetFirmwareVersion(), bleGetMac(), bleRecordEntryCount(), bleRecordIsActive(), LogTagInfo, description (+28 more)

### Community 101 - ".parseObject"
Cohesion: 0.07
Nodes (7): jd, lp, op, qd, rp, tc, wh

### Community 102 - "Yp"
Cohesion: 0.08
Nodes (3): constructor(), setValue(), Yp

### Community 105 - "xd"
Cohesion: 0.10
Nodes (5): ad, md(), sd, xd, yd

### Community 107 - "app.js"
Cohesion: 0.11
Nodes (20): board, cache, ghost, io, loader, loadGeometry(), onScroll(), open3D() (+12 more)

### Community 108 - "co"
Cohesion: 0.15
Nodes (22): ao, bo(), co(), Do(), fo(), go(), ho(), jo() (+14 more)

### Community 109 - ".constructor"
Cohesion: 0.19
Nodes (19): addPointer(), dollyIn(), dollyOut(), getZoomScale(), handleMouseDownDolly(), handleMouseDownPan(), handleMouseDownRotate(), handleMouseMoveDolly() (+11 more)

### Community 115 - "bd"
Cohesion: 0.15
Nodes (4): bd, pd(), rd, td

### Community 116 - "bi"
Cohesion: 0.08
Nodes (8): bi, ci(), ia, nc, ph, rh, uh, yi

### Community 117 - "supervisor.cpp"
Cohesion: 0.14
Nodes (8): State machine changes, bleAllConnected(), bleAnyConnected(), bleConnectWheel(), bleResetMotorWriteOk(), bleResetNotifyTimers(), bleSetKey(), _wheelActive()

### Community 119 - "vl"
Cohesion: 0.23
Nodes (20): vl(), b(), D(), E(), f(), g(), I(), L() (+12 more)

### Community 120 - "arduino"
Cohesion: 0.29
Nodes (3): calculateMotorCommand(), joystickToMotorCommand(), printMotorCommand()

### Community 122 - "ou"
Cohesion: 0.14
Nodes (6): au, su, _u(), vu(), wu(), yu()

### Community 126 - "cadquery"
Cohesion: 0.25
Nodes (11): body(), dummies(), front(), main(), _shell(), sled(), stem_base(), vol() (+3 more)

### Community 127 - "ya"
Cohesion: 0.23
Nodes (8): v(), ya(), d(), f(), g(), u(), x(), y()

### Community 130 - "led_control.h"
Cohesion: 0.20
Nodes (15): ledFlashConfirm(), ledInit(), ledSetAssistLevel(), ledSetBattery(), ledSetBleMode(), _ledSetDuty(), ledSetHillHold(), _ledSetMode() (+7 more)

### Community 133 - "bt"
Cohesion: 0.12
Nodes (9): ba(), ja(), bt(), Rt(), ka(), kl(), pa(), Pl() (+1 more)

### Community 134 - ".parse"
Cohesion: 0.25
Nodes (5): s(), r(), i(), pp, si()

### Community 136 - ".constructor"
Cohesion: 0.20
Nodes (3): ed(), a(), o()

### Community 137 - "PinMap"
Cohesion: 0.14
Nodes (45): PinMap, v, pinmapApplyBoot(), pinmapClear(), pinmapDefaults(), pinmapDiscard(), pinmapLearn(), pinmapLoad() (+37 more)

### Community 140 - "ESP32 Arduino Tests"
Cohesion: 0.12
Nodes (16): 1. Prepare Test Build Environment, 2. Open in Arduino IDE, 3. Make Changes, Alternative: Command Line (Automated), API Reference, Assertions, ESP32 Arduino Tests, Framework (+8 more)

### Community 141 - "rbox"
Cohesion: 0.18
Nodes (9): lid(), joint_bottom(), joint_top(), lid(), module_top_smc30(), pinwheel(), rbox(), rloft() (+1 more)

### Community 144 - "ld"
Cohesion: 0.15
Nodes (3): fd(), ld, wd

### Community 146 - "ta"
Cohesion: 0.19
Nodes (3): oa, qa(), za()

### Community 148 - "compare_tx_spp.py"
Cohesion: 0.23
Nodes (6): bag_compare(), _cmd_from_spp_bytes(), diff_sequences(), main(), parse_stream(), summarize()

### Community 150 - "es"
Cohesion: 0.20
Nodes (3): es, mm, Tm

### Community 153 - "build.py"
Cohesion: 0.29
Nodes (5): build(), fix_svg(), main(), serve(), stale()

### Community 154 - ".constructor"
Cohesion: 0.21
Nodes (6): Ft(), Jt(), kt(), Qt(), Yt(), zt()

### Community 155 - "ec"
Cohesion: 0.08
Nodes (4): ec, nh, vc, Xn()

### Community 158 - "yl"
Cohesion: 1.00
Nodes (3): yl(), i(), n()

### Community 159 - "buzzer.h"
Cohesion: 0.29
Nodes (6): buzzerConfigure(), buzzerDeinit(), buzzerInit(), _buzzerOutput(), buzzerStop(), _pmRestoreHardware()

### Community 160 - "generate_tests.py"
Cohesion: 0.21
Nodes (4): m25_wheel_rfcomm README (fake M25 wheel RFCOMM simulator), generate_mapper_tests(), generate_supervisor_state_tests(), main()

### Community 161 - "device_config.h"
Cohesion: 0.20
Nodes (12): AUTO_ARM_ON_CONNECT flag, config show serial command, device_config.h, ENABLE_BATTERY_MONITOR flag, ENABLE_IDLE_WATCHDOG flag, .env, load_env.py, NO_DEADMAN_HARDWARE flag (+4 more)

### Community 162 - "supervisor.h/.cpp"
Cohesion: 0.20
Nodes (9): CommandFrame, ControlState, Core 1, mapper.h/.cpp, remote_control.ino, serial_commands.h, supervisor.h/.cpp, test_mapper (+1 more)

### Community 163 - "eventlog.h"
Cohesion: 0.23
Nodes (9): eventLogClear(), eventLogDump(), eventLogf(), eventLogFlush(), eventLogInit(), eventLogStatus(), eventLogTick(), nvsLoadJsCenter() (+1 more)

### Community 165 - "_MotorCmd"
Cohesion: 0.50
Nodes (4): _MotorCmd, isStop, left, right

### Community 166 - "wi"
Cohesion: 0.17
Nodes (6): fa, li, pi, ri, wi, S()

### Community 169 - "Modular remote enclosure"
Cohesion: 0.18
Nodes (10): Assembly, Compact body (DRAFT), Files, Hardware, Key dimensions, Modular remote enclosure, Open items, Print settings (X1C, PETG) (+2 more)

### Community 170 - "onTouchMove"
Cohesion: 0.27
Nodes (11): handleKeyDown(), handleMouseMoveRotate(), handleTouchMoveDolly(), handleTouchMoveDollyPan(), handleTouchMoveDollyRotate(), handleTouchMovePan(), handleTouchMoveRotate(), onTouchMove() (+3 more)

### Community 174 - "button.h"
Cohesion: 0.25
Nodes (4): buttonsInit(), buttonsPrintDebug(), init(), tick()

### Community 178 - "jn"
Cohesion: 0.22
Nodes (3): iu, jn(), nu

### Community 180 - "Hn"
Cohesion: 0.07
Nodes (6): em, Hn, na, ql, Sc, yc

### Community 181 - ".constructor"
Cohesion: 0.38
Nodes (5): da(), r(), A(), C(), R()

### Community 182 - "nm"
Cohesion: 0.27
Nodes (3): nm, a(), o()

### Community 183 - "ra"
Cohesion: 0.22
Nodes (4): Ea(), ra, Ys(), zs

### Community 186 - "profiles.h"
Cohesion: 0.47
Nodes (3): getProfileById(), getProfileByName(), loadProfileParams()

### Community 188 - ".raycast"
Cohesion: 0.11
Nodes (4): gd(), pu, uu, xc()

### Community 193 - "tests/README.md"
Cohesion: 0.25
Nodes (5): tests/, Hardware Setup, Libraries, Pin Connections, Troubleshooting

### Community 195 - "fu"
Cohesion: 0.14
Nodes (5): bu(), fu(), gu(), hu, ku()

### Community 196 - "Architecture"
Cohesion: 0.29
Nodes (7): ADC constraint, Architecture, BLE threading, Configuration priority, Data flow, Key files, Supervisor states

### Community 197 - "OrbitControls.js"
Cohesion: 0.29
Nodes (6): _changeEvent, _endEvent, _plane, _ray, _startEvent, TILT_LIMIT

### Community 198 - "getSecondPointerPosition"
Cohesion: 0.52
Nodes (7): getSecondPointerPosition(), handleTouchStartDolly(), handleTouchStartDollyPan(), handleTouchStartDollyRotate(), handleTouchStartPan(), handleTouchStartRotate(), onTouchStart()

### Community 203 - "bleIsConnected"
Cohesion: 0.12
Nodes (23): bleGetBattery(), bleIsConnected(), _bleMotorTask(), bleRequestCruiseValues(), bleRequestFirmwareVersion(), bleRequestSOC(), bleSendAssistLevel(), bleSendHillHold() (+15 more)

### Community 204 - "Usage Examples"
Cohesion: 0.33
Nodes (6): Basic Connection (No Encryption), Connection with Encryption, Power-Efficient Notifications (Recommended), Scanning for Devices, Synchronous Wrappers, Usage Examples

### Community 205 - "Three Usage Patterns"
Cohesion: 0.33
Nodes (6): 1. Callback Pattern (Event-Driven), 2. Queue Pattern (Sequential Processing), 3. Polling Pattern (Not Recommended), Implementation in m25_bluetooth_ble.py, Internal Flow, Three Usage Patterns

### Community 209 - "zl"
Cohesion: 0.28
Nodes (6): A(), ol(), zl(), b(), E(), T()

### Community 211 - "m25_ble.h/.cpp"
Cohesion: 0.40
Nodes (5): bleStartMotorTask(), Core 0, fake_wheel/, m25_ble.h/.cpp, M25 wheels (hardware)

### Community 212 - "ai"
Cohesion: 0.40
Nodes (3): ai(), fi(), vi

### Community 214 - "PinFnInfo"
Cohesion: 0.40
Nodes (5): PinFnInfo, dflt, key, label, nvsKey

### Community 215 - "Benefits"
Cohesion: 0.29
Nodes (7): Benefits, ✅ Documentation in Code, ✅ Memory Efficiency, ✅ No Manual Synchronization, ✅ Single Source of Truth, ✅ Type Safety, ✅ Validated Behavior

### Community 217 - "Enclosure preview site"
Cohesion: 0.50
Nodes (3): Enclosure preview site, GitHub Pages, Run

### Community 224 - "_ScCalStep"
Cohesion: 0.40
Nodes (5): _ScCalStep, hi, lo, pin, sign

## Ambiguous Edges - Review These
- `nvsSaveJsRange()` → `ROADMAP 2.6: persist joystick full-range calibration to NVS (marked pending)`  [AMBIGUOUS]
  ROADMAP.md · relation: references
- `fake_wheel README` → `wifi_joystick README`  [AMBIGUOUS]
  archive/wifi_joystick/README.md · relation: references

## Knowledge Gaps
- **244 isolated node(s):** `NONE`, `ERROR`, `WARN`, `INFO`, `DEBUG` (+239 more)
  These have ≤1 connection - possible missing edges or undocumented components. (Counts symbols only; 1631 node(s) total have ≤1 connection when file, concept and rationale nodes are included.)
- **87 thin communities (<3 nodes) omitted from report** — run `graphify query` to explore isolated nodes.

## Suggested Questions
_Questions this graph is uniquely positioned to answer:_

- **Why does `fake_wheel README` connect `m25_protocol.h` to `_connectWheel`?**
  _High betweenness centrality (0.033) - this node is a cross-community bridge._
- **Are the 70 inferred relationships involving `_scDispatch()` (e.g. with `buttonsPrintDebug()` and `eventLogClear()`) actually correct?**
  _`_scDispatch()` has 70 INFERRED edges - model-reasoned connections that need verification._
- **What connects `NONE`, `ERROR`, `WARN` to the rest of the system?**
  _244 weakly-connected nodes found - possible documentation gaps or missing edges._
- **Should `m25_ble.cpp` be split into smaller, more focused modules?**
  _Cohesion score 0.05023796932839767 - nodes in this community are weakly interconnected._
- **Why does `wifi_joystick README` connect `_connectWheel` to `m25_protocol.h`?**
  _High betweenness centrality (0.033) - this node is a cross-community bridge._

### Low-confidence Hints
_AMBIGUOUS edges — the extractor was unsure. Verify before acting on these._

- **What is the exact relationship between `nvsSaveJsRange()` and `ROADMAP 2.6: persist joystick full-range calibration to NVS (marked pending)`?**
  _Edge tagged AMBIGUOUS (relation: references) - confidence is low._
- **What is the exact relationship between `fake_wheel README` and `wifi_joystick README`?**
  _Edge tagged AMBIGUOUS (relation: references) - confidence is low._