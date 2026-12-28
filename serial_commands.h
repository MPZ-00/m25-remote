/*
 * serial_commands.h - Interactive serial command interface + logger controls
 *
 * All commands are newline-terminated ASCII strings sent over UART
 * (USB-CDC, 115200 baud).  Call serialInit() in setup() and serialTick()
 * every loop iteration.
 *
 * Available commands
 * ------------------
 *   help / ?                    List all commands
 *   status                      Full status: state, wheels, telemetry, watchdogs, record
 *   log                         Show logger level + tag status
 *   log level <...>             Set logger level (none/error/warn/info/debug/verbose)
 *   log tag <name> <on|off>     Enable/disable one logger tag
 *   log all <on|off>            Enable/disable all logger tags
 *   log mask <value>            Set all tags at once (bits as in Logger.h)
 *   debug ...                   Compatibility alias to log controls
 *   js                          One-shot joystick snapshot (raw + normalized + direction)
 *   ble                         BLE connection status for each wheel
 *   wheels                      Verbose per-wheel status + key
 *   wheels <dual|left|right>    Switch wheel mode at runtime (persisted, reconnects)
 *   telemetry                   Request fresh telemetry from wheels + print cached values
 *   assist <0|1|2>              Set assist level  0=indoor  1=outdoor  2=learning  (persisted to NVS)
 *   hillhold <on|off>           Toggle hill hold (only when motors stopped)
 *   recal                       Recalibrate joystick center position
 *   cal full [hold_ms]          Step-by-step directional cal (fwd/bwd/left/right; samples 1200ms once deflected)
 *   deadzone [3-30]             Show/set joystick deadzone in % of travel (NVS)
 *   autoarm [on|off]            Show/set arm on BLE connect (NVS)
 *   armhold [300-5000]          Show/set assist hold ms for arm/disarm (NVS)
 *   idledisarm [10-1800]        Show/set idle auto-disarm seconds (NVS)
 *   sendrate [20-300]           Show/set ms between commands to the wheels (NVS)
 *   selftest                    Schedule hardware self-test for next boot (NVS)
 *   fwd [speed] [ms]            Drive straight forward at speed% for ms (default 30%% 2000ms, max 5s)
 *   bwd [speed] [ms]            Drive straight backward (same defaults)
 *   arm                         Arm motors (PAIRED -> ARMED, manual mode only)
 *   disarm                      Disarm motors (ARMED/DRIVING -> PAIRED, safe stop first)
 *   stop                        Software emergency stop (enters FAILSAFE state)
 *   reset                       Clear FAILSAFE state -> reconnect
 *   reconnect                   Trigger BLE reconnect
 *   disconnect                  Force-disconnect all wheels
 *   record start [N]            Record BLE traffic for N seconds (default 10), auto-dumps on expiry
 *   record stop                 Stop recording early
 *   record dump                 Print captured traffic log
 *   autoreconnect <on|off>      Enable/disable auto-reconnect
 *   power off                   Turn device off (enters deep sleep)
 *   battery                     Print battery % (requires ENABLE_BATTERY_MONITOR)
 *
 * Logger tag controls
 * -------------------
 *   joystick, motor, heartbeat, ble, button, state, telemetry, tx, auth
 *
 * Integration in remote_control.ino
 * ----------------------------------
 *   1.  Declare a SerialContext and fill in all pointers (after state vars).
 *   2.  Call serialInit(ctx) at the end of setup().
 *   3.  Call serialTick(ctx) at the top of loop().
 *   4.  Prefer logger tags for diagnostics:
 *         log tag motor on
 */

#ifndef SERIAL_COMMANDS_H
#define SERIAL_COMMANDS_H

#include <Arduino.h>
#include "device_config.h"
#include "nvs_config.h"
#include "pinmap.h"
#include "buzzer.h"
#include "eventlog.h"
#include "types.h"
#include "mapper.h"
#include "led_control.h"
#include "joystick.h"
#include "motor_control.h"
#include "m25_ble.h"
#include "Logger.h"
#include "version.h"
#include <esp_chip_info.h>
#include <BLEDevice.h>
#include <stdarg.h>
 // Note: WiFi.h is NOT included here - the WiFi stack adds ~500 kB to the binary.
 // Define ENABLE_WIFI in device_config.h and add #include <WiFi.h> in sketch
 // if WiFi status is needed in sysinfo.

struct LogTagInfo {
    uint32_t    tag;
    const char* name;
    const char* description;
};

static const LogTagInfo _logTagTable[] = {
    { TAG_JOYSTICK,   "joystick",  "Joystick values (~5 Hz)" },
    { TAG_MOTOR,      "motor",     "Motor commands (20 Hz)" },
    { TAG_SUPERVISOR, "heartbeat", "Loop/supervisor heartbeat" },
    { TAG_BLE,        "ble",       "BLE events & errors" },
    { TAG_BUTTON,     "button",    "Button press events" },
    { TAG_SUPERVISOR, "state",     "State transition details" },
    { TAG_TELEMETRY,  "telemetry", "BLE telemetry responses" },
    { TAG_TX,         "tx",        "Raw BLE TX/RX hex dumps" },
    { TAG_AUTH,       "auth",      "RFCOMM auth/pairing and SPP events" },
};
static const uint8_t _logTagCount = sizeof(_logTagTable) / sizeof(_logTagTable[0]);

static bool _scTryGetTagByName(const char* name, uint32_t* outTag) {
    if (!name || !outTag) return false;
    for (uint8_t i = 0; i < _logTagCount; i++) {
        if (strcmp(name, _logTagTable[i].name) == 0) {
            *outTag = _logTagTable[i].tag;
            return true;
        }
    }
    return false;
}

static const char* _scLevelName(LogLevel level) {
    switch (level) {
    case LogLevel::NONE: return "none";
    case LogLevel::ERROR: return "error";
    case LogLevel::WARN: return "warn";
    case LogLevel::INFO: return "info";
    case LogLevel::DEBUG: return "debug";
    case LogLevel::VERBOSE: return "verbose";
    default: return "?";
    }
}

static bool _scTryParseLevel(const char* text, LogLevel* outLevel) {
    if (!text || !outLevel) return false;
    if (strcmp(text, "none") == 0) { *outLevel = LogLevel::NONE; return true; }
    if (strcmp(text, "error") == 0) { *outLevel = LogLevel::ERROR; return true; }
    if (strcmp(text, "warn") == 0) { *outLevel = LogLevel::WARN; return true; }
    if (strcmp(text, "info") == 0) { *outLevel = LogLevel::INFO; return true; }
    if (strcmp(text, "debug") == 0) { *outLevel = LogLevel::DEBUG; return true; }
    if (strcmp(text, "verbose") == 0) { *outLevel = LogLevel::VERBOSE; return true; }
    return false;
}

// Forward declaration
class Supervisor;

// ---------------------------------------------------------------------------
// Caller-supplied context: pointers into state in remote_control.ino
// and function pointers for state transitions (avoids extern linkage issues
// with static variables).
// ---------------------------------------------------------------------------
struct SerialContext {
    SystemState* state;
    uint8_t* assistLevel;
    bool* hillHoldOn;
    Supervisor* supervisor;
    MapperConfig* mapperCfg;       // for speed limit read/write
    Mapper* mapper;                // mapper holds a private config copy; write changes through
    void (*fnEnterOff)();
    bool (*fnRecalibrate)();
    uint32_t* armHoldMs;
#ifdef ENABLE_BATTERY_MONITOR
    int* batteryPct;
#endif
};

// ---------------------------------------------------------------------------
// Internal: line-receive state
// ---------------------------------------------------------------------------
static char    _scBuf[128];
static uint8_t _scBufLen = 0;

// Human-readable state names (must match SystemState order)
static const char* const _stateNames[] = {
    "BOOT", "CONNECTING", "READY", "OPERATING", "ERROR", "OFF"
};

static const bool _scSourceEnvAvailable = (ENV_PROFILE_AVAILABLE != 0);
static const char _scSourceEnvLeftMac[] = ENV_LEFT_WHEEL_MAC;
static const char _scSourceEnvRightMac[] = ENV_RIGHT_WHEEL_MAC;
static const uint8_t _scSourceEnvLeftKey[16] = ENV_ENCRYPTION_KEY_LEFT;
static const uint8_t _scSourceEnvRightKey[16] = ENV_ENCRYPTION_KEY_RIGHT;

// Default source: the build-time values from device_config.h (unchanged by load_env.py)
static const char _scSourceDefaultLeftMac[] = LEFT_WHEEL_MAC;
static const char _scSourceDefaultRightMac[] = RIGHT_WHEEL_MAC;
static const uint8_t _scSourceDefaultLeftKey[16] = ENCRYPTION_KEY_LEFT;
static const uint8_t _scSourceDefaultRightKey[16] = ENCRYPTION_KEY_RIGHT;

static void _scCmdOut(const char* msg);
static void _scCmdOutf(const char* fmt, ...);

// ---------------------------------------------------------------------------
// Speed percent <-> km/h, derived from M25_SPEED_SCALE / M25_MAX_SPEED_MMPS.
// ---------------------------------------------------------------------------
static const float _scKmhPerPct = (float)(M25_SPEED_SCALE * 0.0036f);
static const float _scMaxKmh = (float)(M25_MAX_SPEED_MMPS * 0.0036f);

static float _scPctToKmh(int pct) {
    float kmh = pct * _scKmhPerPct;
    return (kmh > _scMaxKmh) ? _scMaxKmh : kmh;
}

static int _scKmhToPct(float kmh) {
    int pct = (int)roundf(kmh / _scKmhPerPct);
    if (pct < 0) pct = 0;
    if (pct > 100) pct = 100;
    return pct;
}

// ---------------------------------------------------------------------------
// Internal print helpers
// ---------------------------------------------------------------------------
static void _scPrintHelp() {
    _scCmdOut("M25 Remote Control " FW_VERSION_STRING);
    _scCmdOut("--- Commands ---");
    _scCmdOut("  help / ?                  This message");
    _scCmdOut("  status                    Full system status (state, wheels, telemetry, watchdogs)");
    _scCmdOut("  sysinfo                   Chip, heap, uptime, WiFi/BT status");
    _scCmdOut("--- Logging ---");
    _scCmdOut("  log                       Show logger level and tags");
    _scCmdOut("  log level <none|error|warn|info|debug|verbose>");
    _scCmdOut("  log tag <name> <on|off>   names: joystick|motor|heartbeat|ble|button|state|telemetry|tx|auth");
    _scCmdOut("  log all <on|off>          Enable/disable all tags");
    _scCmdOut("  log mask <value>          Set all tags at once, e.g. 0xFDFB7 = all but tx, motor, joystick");
    _scCmdOut("  debug ...                 Compatibility alias for existing scripts");
    _scCmdOut("  txstats [reset]           Show/reset BLE TX command counters");
    _scCmdOut("  log stop <on|off>         Enable/disable STOP lines in motor logs");
    _scCmdOut("  log stop every <N>        Print every Nth STOP line (when enabled)");
    _scCmdOut("  log show                  Show current log-filter settings");
    _scCmdOut("  js                        One-shot joystick snapshot (includes direction)");
    _scCmdOut("  buttons                   Button hardware and state details");
    _scCmdOut("  pinmap [show]             Button/LED/buzzer GPIOs: active, saved, staged + free pins");
    _scCmdOut("  pinmap free               Pins still available");
    _scCmdOut("  pinmap btn <estop|hill|assist|power> <gpio> [nc|no]   Stage a button pin");
    _scCmdOut("  pinmap led <status|battery|hill|assist|ble> <gpio>    Stage an LED pin");
    _scCmdOut("  pinmap buzzer <gpio> [passive|active]                 Stage the buzzer pin");
    _scCmdOut("  pinmap save | discard     Save staged pins (refused while any pin is used twice) / drop them");
    _scCmdOut("  pinmap learn [btn|led|buzzer]  Guided assignment, answer y/n/s/c (needs 'scan off')");
    _scCmdOut("  pinmap reset              Back to build-default pins (applies after restart)");
    _scCmdOut("  ble                       Quick BLE connection status");
    _scCmdOut("  wheels                    Verbose per-wheel status + masked key");
    _scCmdOut("  wheels <dual|left|right>  Switch wheel mode (persisted, reconnects)");
    _scCmdOut("  telemetry                 Request fresh telemetry from wheels + print cached values");
    _scCmdOut("--- Recording ---");
    _scCmdOut("  record start [N]          Record BLE traffic for N seconds (default 10)");
    _scCmdOut("  record stop               Stop recording early");
    _scCmdOut("  record dump               Print captured traffic log");
    _scCmdOut("--- Connection ---");
    _scCmdOut("  autoreconnect <on|off>    Enable/disable auto-reconnect");
    _scCmdOut("  disconnect                Force-disconnect all wheels");
    _scCmdOut("  scan [on|off]             off = stop looking for wheels, ignore all reconnects (not persisted)");
    _scCmdOut("  reconnect                 Force BLE reconnect");
    _scCmdOut("  setmac <left|right> <MAC> Change wheel MAC (disconnects)");
    _scCmdOut("  setkey <left|right> <hex> Change AES key (32 hex chars)");
    _scCmdOut("--- Control ---");
    _scCmdOut("  assist <0|1|2>            Set assist level  0=indoor  1=outdoor  2=learning  (persisted)");
    _scCmdOut("  speed <2.0-8.5>           Set normal-mode max speed in km/h (persisted)  8.5=legal max");
    _scCmdOut("  curve <0.1-5.0>           Joystick response curve (persisted)  1.0=linear, >1=softer near center");
    _scCmdOut("  ramp <0-1000>             Max speed change per second, in speed-percent (persisted)  0=disabled");
    _scCmdOut("  turnreduction <0-1>       Inner-wheel turn softening (persisted)  0=none, 1=inner wheel stops");
    _scCmdOut("  reverse [0.1-1]           Max reverse speed as fraction of forward (persisted)  1=same as forward");
    _scCmdOut("  feel [name]               List (with current values) or apply a preset, showing the diff: learning|indoor|outdoor");
    _scCmdOut("  hillhold <on|off>         Toggle hill hold");
    _scCmdOut("  recal                     Recalibrate joystick center (keep stick centered)");
    _scCmdOut("  cal full [s]              Full-range cal: wiggle stick to all corners (default 5s, persisted)");
    _scCmdOut("  deadzone [3-30]           Show or set joystick deadzone in %% of travel (persisted)");
    _scCmdOut("  autoarm [on|off]          Arm automatically on connect (persisted)");
    _scCmdOut("  armhold [300-5000]        Assist hold time in ms to arm/disarm (persisted)");
    _scCmdOut("  sendrate [20-300]         ms between commands to the wheels, higher = less radio traffic (persisted)");
    _scCmdOut("  idledisarm [10-1800]      Seconds of untouched stick before auto-disarm (persisted)");
    _scCmdOut("  selftest                  Run LED/button/joystick self-test on next boot");
    _scCmdOut("  logfile [dump|clear]      Flash event log status, print, or erase");
    _scCmdOut("  arm                       Arm motors (PAIRED -> ARMED)");
    _scCmdOut("  fwd [speed] [ms]          Drive forward  (default 30%% 2000ms, max 5s) - compare tx with python");
    _scCmdOut("  bwd [speed] [ms]          Drive backward (default 30%% 2000ms, max 5s)");
    _scCmdOut("  disarm                    Disarm motors (ARMED/DRIVING -> PAIRED)");
    _scCmdOut("  stop                      Software emergency stop (-> FAILSAFE)");
    _scCmdOut("  reset                     Clear FAILSAFE state -> reconnect");
    _scCmdOut("--- Config (NVS) ---");
    _scCmdOut("  config show               Print MACs, masked keys, assist level (NVS vs build default)");
    _scCmdOut("  config reset              Clear NVS; build defaults on next boot");
    _scCmdOut("  config source <env|default>  Persist+apply credential source now, then reconnect");
    _scCmdOut("                               env requires build-time .env values");
    _scCmdOut("--- System ---");
    _scCmdOut("  power off                 Turn device off (enter deep sleep)");
    _scCmdOut("  restart                   Restart the ESP32");
#ifdef ENABLE_BATTERY_MONITOR
    _scCmdOut("  battery                   Print battery %");
#endif
    _scCmdOut("----------------");
}

static void _scPrintLoggerSettings() {
    Logger& logger = Logger::instance();
    uint32_t tagMask = logger.getTagMask();

    _scCmdOut("--- Logger Settings ---");
    _scCmdOutf("Level: %s", _scLevelName(logger.getLevel()));
    _scCmdOutf("Tag mask: 0x%08lX", (unsigned long)tagMask);
    _scCmdOut("Tag         Status  Description");
    _scCmdOut("----------  ------  ----------------------------------");
    for (uint8_t i = 0; i < _logTagCount; i++) {
        bool enabled = (tagMask & _logTagTable[i].tag) != 0;
        _scCmdOutf("%-10s  %-6s  %s",
            _logTagTable[i].name,
            enabled ? "ON" : "off",
            _logTagTable[i].description);
    }
}

static void _scPrintStatus(const SerialContext& ctx) {
    _scCmdOut("=== Remote Control Status ===");

    // --- Supervisor state ---
    if (ctx.supervisor) {
        SupervisorState supState = ctx.supervisor->getState();
        const char* stateName = supervisorStateToString(supState);
        char stateLine[160];
        snprintf(stateLine, sizeof(stateLine), "[State]    %s", stateName);
        if (supState == SUPERVISOR_ARMED) {
            uint32_t remMs = ctx.supervisor->getArmedIdleRemainingMs();
            uint32_t armMs = ctx.supervisor->getConfig().armIdleTimeoutMs;
            uint32_t usedMs = armMs - remMs;
            char suffix[96];
            snprintf(suffix, sizeof(suffix), "  (idle %.1f s / %.0f s before auto-disarm)",
                usedMs / 1000.0f, armMs / 1000.0f);
            strlcat(stateLine, suffix, sizeof(stateLine));
        }
        _scCmdOut(stateLine);
        if (ctx.supervisor->isConnectHeld()) {
            _scCmdOut("[State] scan OFF - not looking for wheels ('scan on' to resume)");
        }

        // Reconnect info
        uint8_t retries = ctx.supervisor->getReconnectAttempts();
        uint8_t maxRet = ctx.supervisor->getConfig().maxReconnectAttempts;
        if (retries > 0 || supState == SUPERVISOR_CONNECTING) {
            _scCmdOutf("[Reconnect] %d / %d attempts", retries, maxRet);
        }
    }
    else {
        uint8_t si = (uint8_t)*ctx.state;
        const char* sname = (si < 6) ? _stateNames[si] : "?";
        _scCmdOutf("[State]    %s", sname);
    }

    // --- BLE connection ---
    bool leftConn = bleIsConnected(WHEEL_LEFT);
    bool rightConn = bleIsConnected(WHEEL_RIGHT);
    _scCmdOutf("[BLE]      Left=%-5s  Right=%-5s  autoReconn=%s",
        leftConn ? "OK" : "disc",
        rightConn ? "OK" : "disc",
        bleGetAutoReconnect() ? "ON" : "off");

    // --- Per-wheel telemetry ---
    {
        auto printWheel = [](const char* label, int idx, bool conn) {
            char line[192];
            char mac[18] = "??:??:??:??:??:??";
            bleGetMac(idx, mac, sizeof(mac));
            snprintf(line, sizeof(line), "[Wheel %s]  %s", label, mac);
            if (!conn) {
                strlcat(line, "  (not connected)", sizeof(line));
                _scCmdOut(line);
                return;
            }
            int8_t batt = bleGetBattery(idx);
            if (batt >= 0) {
                char seg[32];
                snprintf(seg, sizeof(seg), "  battery=%d%%", batt);
                strlcat(line, seg, sizeof(line));
            }
            else {
                strlcat(line, "  battery=--", sizeof(line));
            }
            uint8_t maj = 0, min = 0, patch = 0;
            if (bleGetFirmwareVersion(idx, maj, min, patch)) {
                char seg[32];
                snprintf(seg, sizeof(seg), "  FW=%d.%d.%d", maj, min, patch);
                strlcat(line, seg, sizeof(line));
            }
            else {
                strlcat(line, "  FW=--", sizeof(line));
            }
            float dist = bleGetDistanceKm(idx);
            if (dist >= 0.0f) {
                char seg[32];
                snprintf(seg, sizeof(seg), "  dist=%.2f km", dist);
                strlcat(line, seg, sizeof(line));
            }
            else {
                strlcat(line, "  dist=--", sizeof(line));
            }
            _scCmdOut(line);
            };
        printWheel("Left ", WHEEL_LEFT, leftConn);
        printWheel("Right", WHEEL_RIGHT, rightConn);
    }

    // --- Watchdog timers (only meaningful when armed/driving) ---
    if (ctx.supervisor) {
        SupervisorState supState = ctx.supervisor->getState();
        if (supState == SUPERVISOR_ARMED || supState == SUPERVISOR_DRIVING) {
            const SupervisorConfig& cfg = ctx.supervisor->getConfig();
            uint32_t sinceInput = ctx.supervisor->getTimeSinceLastInput();
            uint32_t sinceLink = ctx.supervisor->getTimeSinceLastLink();
            _scCmdOutf("[Watchdog] input=%.2f s (limit %.1f s)  link=%.2f s (limit %.1f s)%s",
                sinceInput / 1000.0f, cfg.inputTimeoutMs / 1000.0f,
                sinceLink / 1000.0f, cfg.linkTimeoutMs / 1000.0f,
                ctx.supervisor->isInputTimeout() || ctx.supervisor->isLinkTimeout() ? "  *** TIMEOUT ***" : "");
        }
    }

    // --- Assist / hill hold / speed ---
    _scCmdOutf("[Assist]   %s  HillHold=%s",
        assistConfigs[*ctx.assistLevel].name,
        *ctx.hillHoldOn ? "ON" : "off");
    if (ctx.mapperCfg) {
        _scCmdOutf("[Speed]    Normal=%.1f km/h  Slow=%.1f km/h  Fast=%.1f km/h  (use 'speed <2.0-8.5>' to change normal)",
            _scPctToKmh(ctx.mapperCfg->maxSpeedNormal),
            _scPctToKmh(ctx.mapperCfg->maxSpeedSlow),
            _scPctToKmh(ctx.mapperCfg->maxSpeedFast));
        _scCmdOutf("[Feel]     curve=%.2f  ramp=%.2f%%/s  turnreduction=%.2f  (or 'feel <name>' for a preset)",
            ctx.mapperCfg->curve,
            ctx.mapperCfg->rampRate,
            ctx.mapperCfg->turnReduction);
    }

#ifdef ENABLE_BATTERY_MONITOR
    if (ctx.batteryPct) {
        _scCmdOutf("[Battery]  %d %%", *ctx.batteryPct);
    }
#endif

    // --- Logger status ---
    Logger& logger = Logger::instance();
    uint32_t tagMask = logger.getTagMask();
    _scCmdOutf("[Log]      level=%s  tags=0x%08lX",
        _scLevelName(logger.getLevel()),
        (unsigned long)tagMask);

    // --- Record status ---
    if (bleRecordIsActive()) {
        _scCmdOutf("[Record]   ACTIVE  (%d entries so far)",
            (int)bleRecordEntryCount());
    }
    else {
        uint32_t cnt = bleRecordEntryCount();
        if (cnt > 0) {
            _scCmdOutf("[Record]   idle  (last capture: %d entries - use 'record dump')", (int)cnt);
        }
        else {
            _scCmdOut("[Record]   idle  (use 'record start [s]' to capture)");
        }
    }

    _scCmdOut("=============================");
}

static void _scPrintBle() {
    _scCmdOutf("[BLE] Left  (%s): %s",
        LEFT_WHEEL_MAC,
        bleIsConnected(WHEEL_LEFT) ? "connected" : "disconnected");
    _scCmdOutf("[BLE] Right (%s): %s",
        RIGHT_WHEEL_MAC,
        bleIsConnected(WHEEL_RIGHT) ? "connected" : "disconnected");
    _scCmdOutf("[BLE] allConnected=%s  anyConnected=%s",
        bleAllConnected() ? "YES" : "no",
        bleAnyConnected() ? "yes" : "NO");
}

#ifndef NO_JOYSTICK
// Cal blocks loop(), so the buzzer pattern must be advanced here
static void _scCalWait(unsigned long ms) {
    unsigned long end = millis() + ms;
    while (millis() < end) {
        buzzerTick();
        delay(5);
    }
}

static bool _scCalWaitForCenter(unsigned long timeoutMs) {
    const unsigned long settleMs = 300;
    unsigned long start = millis();
    unsigned long nearSince = 0;
    while (millis() - start < timeoutMs) {
        if (joystickRawNearExpectedCenter(joystickReadRaw())) {
            if (nearSince == 0) nearSince = millis();
            if (millis() - nearSince >= settleMs) return true;
        }
        else {
            nearSince = 0;
        }
        _scCalWait(10);
    }
    return false;
}

// Near the pre-cal center; the range isn't known yet, so half the minimum span is the bar
static bool _scCalWaitForRelease(unsigned long timeoutMs) {
    const int tol = JOYSTICK_MIN_HALF_SPAN / 2;
    unsigned long start = millis();
    while (millis() - start < timeoutMs) {
        JoystickRaw r = joystickReadRaw();
        if (abs(r.x - _jsXCenter) < tol && abs(r.y - _jsYCenter) < tol) return true;
        _scCalWait(10);
    }
    return false;
}

struct _ScCalStep { int pin; int sign; JoystickRaw lo, hi; };

static uint8_t _scPinGpio(int pin) { return pin ? JOYSTICK_Y_PIN : JOYSTICK_X_PIN; }

// pin -1 = whichever moves most, sign 0 = either way; the first push defines the mapping
static bool _scCalStepRun(int step, const char* label, int wantPin, int wantSign,
                          unsigned long holdMs, _ScCalStep& out) {
    _scCmdOutf("[Cal] Step %d/4 --- Push stick %s and hold ---", step, label);
    const JoystickRaw c = joystickPinCenter();
    const unsigned long timeoutMs = 20000;
    unsigned long start = millis();
    out.pin = -1;
    while (out.pin < 0) {
        if (millis() - start >= timeoutMs) {
            _scCmdOut("[Cal]   no matching movement in 20s - aborted, previous cal kept");
            return false;
        }
        JoystickRaw r = joystickReadPins();
        const int d[2] = { r.x - c.x, r.y - c.y };
        for (int pin = 0; pin < 2; pin++) {
            if (wantPin >= 0 && pin != wantPin) continue;
            if (wantPin < 0 && abs(d[pin]) < abs(d[1 - pin])) continue;
            int sign = (d[pin] > 0) ? 1 : -1;
            if (abs(d[pin]) >= JOYSTICK_MIN_HALF_SPAN && (wantSign == 0 || sign == wantSign)) {
                out.pin = pin;
                out.sign = sign;
                break;
            }
        }
        _scCalWait(10);
    }
    _scCmdOut("[Cal]   sampling...");
    joystickSampleExtremes(holdMs, out.lo, out.hi);
    buzzerPlay(BUZZ_BUTTON);
    const int peak = out.pin ? (out.sign > 0 ? out.hi.y : out.lo.y) : (out.sign > 0 ? out.hi.x : out.lo.x);
    const int ctr = out.pin ? c.y : c.x;
    _scCmdOutf("[Cal]   registered GPIO%u %+d (raw %d)", _scPinGpio(out.pin), peak - ctr, peak);
    if (step < 4) {
        _scCmdOut("[Cal]   release to center");
        _scCalWaitForRelease(5000);
    }
    return true;
}
// Shared by 'cal full' and the boot self-test; sup may be null (boot sets the arm lock itself)
static bool _scRunFullCal(unsigned long holdMs, Supervisor* sup) {
    _ScCalStep fwd, back, left, right;
    bool ok = _scCalStepRun(1, "FORWARD (away from you)", -1, 0, holdMs, fwd)
        && _scCalStepRun(2, "BACKWARD (toward you)", fwd.pin, -fwd.sign, holdMs, back)
        && _scCalStepRun(3, "LEFT", 1 - fwd.pin, 0, holdMs, left)
        && _scCalStepRun(4, "RIGHT", 1 - fwd.pin, -left.sign, holdMs, right);
    if (!ok) {
        buzzerPlay(BUZZ_WARNING);
        _scCalWait(600);
        return false;
    }

    _scCmdOut("[Cal] Return stick to CENTER and let go");

    // Ranges per physical pin across both of its steps, then relabelled to logical axes
    const int yPin = fwd.pin, xPin = 1 - fwd.pin;
    auto pinLo = [](const _ScCalStep& a, const _ScCalStep& b, int pin) {
        return pin ? min(a.lo.y, b.lo.y) : min(a.lo.x, b.lo.x);
    };
    auto pinHi = [](const _ScCalStep& a, const _ScCalStep& b, int pin) {
        return pin ? max(a.hi.y, b.hi.y) : max(a.hi.x, b.hi.x);
    };
    const int yMin = pinLo(fwd, back, yPin), yMax = pinHi(fwd, back, yPin);
    const int xMin = pinLo(left, right, xPin), xMax = pinHi(left, right, xPin);
    const bool swapXY = (yPin == 0);
    const bool invertY = (fwd.sign < 0);
    const bool invertX = (left.sign > 0);

    const bool oldSwap = joystickMappingSwapped();
    const bool oldInvX = joystickMappingInvertX(), oldInvY = joystickMappingInvertY();
    joystickSetMapping(swapXY, invertX, invertY);
    if (!joystickApplyFullRangeCalibration(xMin, xMax, yMin, yMax)) {
        joystickSetMapping(oldSwap, oldInvX, oldInvY);
        buzzerPlay(BUZZ_WARNING);
        _scCalWait(600);
        _scCmdOut("[Cal] Range rejected - check wiring and repeat 'cal full'");
        return false;
    }
    bool saved = nvsSaveJsRange(_jsXMin, _jsXMax, _jsYMin, _jsYMax)
        && nvsSaveJsMap((swapXY ? 1 : 0) | (invertX ? 2 : 0) | (invertY ? 4 : 0));
    _scCmdOutf("[Cal] Map: fwd/back = GPIO%u%s, left/right = GPIO%u%s",
        _scPinGpio(yPin), invertY ? " (inverted)" : "",
        _scPinGpio(xPin), invertX ? " (inverted)" : "");
    _scCmdOutf("[Cal] Done: X=%d..%d  Y=%d..%d  %s",
        _jsXMin, _jsXMax, _jsYMin, _jsYMax,
        saved ? "(persisted to NVS)" : "(NVS save failed - runtime only)");

    // Boot center may predate the range; only a plausible one unlocks arming
    if (!_scCalWaitForCenter(5000)) {
        buzzerPlay(BUZZ_WARNING);
        _scCalWait(600);
        _scCmdOut("[Cal] Stick did not return to center - let go and run 'recal'");
        return false;
    }
    buzzerPlay(BUZZ_CONFIRM);
    _scCalWait(200);
    if (joystickRecalibrate()) {
        nvsSaveJsCenter(_jsXCenter, _jsYCenter);
        if (sup && sup->isArmInhibited()) {
            sup->setArmInhibit(false);
            _scCmdOut("[Cal] Arming unlocked");
        }
    }
    else {
        _scCmdOut("[Cal] Center not at rest - let go of the stick and run 'recal'");
    }
    _scCmdOut("[Cal] Run 'js' with full deflection to verify norm reaches ~1.0");
    return true;
}
#endif

static void _scPrintJs() {
#ifdef NO_JOYSTICK
    _scCmdOut("[JS] built with NO_JOYSTICK - always centered");
    return;
#else
    // Use a single ADC read so raw and norm values are consistent.
    // Previously two separate reads were made (joystickReadRaw() + joystickRead())
    // which could sample different ADC values and produce misleading log output.
    JoystickRaw  raw = joystickReadRaw();
    JoystickNorm n = joystickNormalize(raw);
    const char* dir = joystickDirectionLabel(n.x, n.y);
    _scCmdOutf("[JS] raw X=%-5d Y=%-5d  ctr X=%-5d Y=%-5d  norm X=%+.3f Y=%+.3f  dz=%s  dir=%s",
        raw.x, raw.y, _jsXCenter, _jsYCenter, n.x, n.y, n.inDeadzone ? "yes" : "no", dir);
    _scCmdOutf("[JS] range X=%d..%d  Y=%d..%d  deadzone %u%%  %s",
        _jsXMin, _jsXMax, _jsYMin, _jsYMax, joystickGetDeadzonePct(),
        joystickHasRangeCalibration()
            ? "(measured)"
            : "(theoretical - run 'cal full', arming locked)");
    _scCmdOutf("[JS] map: fwd/back = GPIO%u%s, left/right = GPIO%u%s",
        joystickMappingSwapped() ? JOYSTICK_X_PIN : JOYSTICK_Y_PIN, joystickMappingInvertY() ? " (inverted)" : "",
        joystickMappingSwapped() ? JOYSTICK_Y_PIN : JOYSTICK_X_PIN, joystickMappingInvertX() ? " (inverted)" : "");
#endif
}

static void _scPrintWheels() {
    blePrintWheelDetails();
}

static void _scPrintSysInfo() {
    _scCmdOutf("[SYS] Firmware: %s", FW_VERSION_STRING);
    // Chip
    esp_chip_info_t chip;
    esp_chip_info(&chip);
    _scCmdOutf("[SYS] Chip    : %s  cores=%d  rev=%d",
        ESP.getChipModel(), chip.cores, chip.revision);
    _scCmdOutf("[SYS] CPU     : %d MHz", ESP.getCpuFreqMHz());
    _scCmdOutf("[SYS] Flash   : %u kB  %s",
        (unsigned)(ESP.getFlashChipSize() / 1024),
        (chip.features & CHIP_FEATURE_EMB_FLASH) ? "embedded" : "external");
    _scCmdOutf("[SYS] Heap    : free=%u B  min-free=%u B",
        ESP.getFreeHeap(), ESP.getMinFreeHeap());
    uint32_t up = millis() / 1000;
    _scCmdOutf("[SYS] Uptime  : %02u:%02u:%02u",
        up / 3600, (up % 3600) / 60, up % 60);
    // BT / BLE
    _scCmdOutf("[BT]  MAC     : %s",
        BLEDevice::getAddress().toString().c_str());
    _scCmdOutf("[BLE] autoRec : %s",
        bleGetAutoReconnect() ? "ON" : "off");
    // WiFi (only when ENABLE_WIFI is defined in device_config.h)
#ifdef ENABLE_WIFI
    wifi_mode_t wmode = WiFi.getMode();
    const char* modeStr =
        wmode == WIFI_MODE_NULL ? "disabled" :
        wmode == WIFI_MODE_STA ? "STA" :
        wmode == WIFI_MODE_AP ? "AP" :
        wmode == WIFI_MODE_APSTA ? "AP+STA" : "?";
    _scCmdOutf("[WiFi] mode   : %s", modeStr);
    if (wmode == WIFI_MODE_STA || wmode == WIFI_MODE_APSTA) {
        _scCmdOutf("[WiFi] SSID   : %s", WiFi.SSID().c_str());
        _scCmdOutf("[WiFi] IP     : %s", WiFi.localIP().toString().c_str());
        _scCmdOutf("[WiFi] RSSI   : %d dBm", WiFi.RSSI());
    }
#else
    _scCmdOut("[WiFi] disabled (ENABLE_WIFI not set)");
#endif
}

// Parse exactly 32 hex characters (no spaces/colons) into 16 bytes.
// Returns true on success.
static bool _scParseHex16(const char* hex, uint8_t* out) {
    if (strlen(hex) != 32) return false;
    for (int i = 0; i < 16; i++) {
        char hi = hex[i * 2];
        char lo = hex[i * 2 + 1];
        auto hexNib = [](char c) -> int {
            if (c >= '0' && c <= '9') return c - '0';
            if (c >= 'a' && c <= 'f') return c - 'a' + 10;
            if (c >= 'A' && c <= 'F') return c - 'A' + 10;
            return -1;
            };
        int h = hexNib(hi), l = hexNib(lo);
        if (h < 0 || l < 0) return false;
        out[i] = (uint8_t)((h << 4) | l);
    }
    return true;
}

static void _scApplySource(const char* lmac, const char* rmac,
    const uint8_t* lkey, const uint8_t* rkey,
    const SerialContext& ctx) {
    bleSetMac(WHEEL_LEFT, lmac);
    bleSetMac(WHEEL_RIGHT, rmac);
    bleSetKey(WHEEL_LEFT, lkey);
    bleSetKey(WHEEL_RIGHT, rkey);

    if (ctx.supervisor) {
        ctx.supervisor->requestReconnect();
    }
}

// Command feedback has priority: always print to serial, and mirror with a prefix-specific tag.
static uint32_t _scCmdTagFromMsg(const char* msg) {
    if (!msg || msg[0] != '[') return TAG_CMD;

    if (strncmp(msg, "[Config]", 8) == 0) return TAG_CONFIG;
    if (strncmp(msg, "[TX]", 4) == 0) return TAG_TX;
    if (strncmp(msg, "[Record]", 8) == 0) return TAG_RECORD;
    if (strncmp(msg, "[Telemetry]", 11) == 0) return TAG_TELEMETRY;
    if (strncmp(msg, "[Battery]", 9) == 0) return TAG_TELEMETRY;
    if (strncmp(msg, "[Sys]", 5) == 0 || strncmp(msg, "[WiFi]", 6) == 0) return TAG_SYS;
    if (strncmp(msg, "[Log]", 5) == 0 || strncmp(msg, "[Serial]", 8) == 0) return TAG_CMD;
    if (strncmp(msg, "[CMD]", 5) == 0) return TAG_CMD;

    return TAG_CMD;
}

static void _scCmdDecorateMsg(const char* msg, char* out, size_t outSize) {
    if (!out || outSize == 0) return;
    if (!msg) {
        out[0] = '\0';
        return;
    }

    // Logger already prints the tag; drop a "[Config]" prefix that would repeat it.
    if (msg[0] == '[') {
        const char* close = strchr(msg, ']');
        const char* tagName = Logger::tagString(_scCmdTagFromMsg(msg));
        size_t nameLen = close ? (size_t)(close - msg - 1) : 0;
        if (close && nameLen == strlen(tagName) && strncasecmp(msg + 1, tagName, nameLen) == 0) {
            const char* rest = close + 1;
            while (*rest == ' ') rest++;
            snprintf(out, outSize, "%s", rest);
            return;
        }
    }

    snprintf(out, outSize, "%s", msg);
}

static void _scCmdOut(const char* msg) {
    if (!msg) return;
    char outBuf[320];
    _scCmdDecorateMsg(msg, outBuf, sizeof(outBuf));
    Logger::instance().logForced(LogLevel::INFO, _scCmdTagFromMsg(msg), __FILE__, __LINE__, "%s", outBuf);
}

static void _scCmdOutf(const char* fmt, ...) {
    if (!fmt) return;
    char buf[256];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    char outBuf[320];
    _scCmdDecorateMsg(buf, outBuf, sizeof(outBuf));
    Logger::instance().logForced(LogLevel::INFO, _scCmdTagFromMsg(buf), __FILE__, __LINE__, "%s", outBuf);
}

// ---------------------------------------------------------------------------
// Drive-feel presets: bundled maxSpeedNormal/curve/rampRate/turnReduction.
// ---------------------------------------------------------------------------
struct DriveFeelPreset {
    const char* name;
    int         maxSpeedNormal;
    float       curve;
    float       rampRate;
    float       turnReduction;
};

static const DriveFeelPreset _scFeelPresets[] = {
    { "learning", 40, 1.5f, 150.0f, 0.6f },
    { "indoor",   60, 1.0f, 0.0f, 0.5f },
    { "outdoor",  80, 1.0f, 0.0f, 0.3f },
};
static const uint8_t _scFeelPresetCount = sizeof(_scFeelPresets) / sizeof(_scFeelPresets[0]);

// ---------------------------------------------------------------------------
// Command dispatcher
// ---------------------------------------------------------------------------
static void _scDispatch(const char* cmd, const SerialContext& ctx) {

    // help / ?
    if (strcmp(cmd, "help") == 0 || strcmp(cmd, "?") == 0) {
        _scPrintHelp();
        return;
    }

    // status
    if (strcmp(cmd, "status") == 0) {
        _scPrintStatus(ctx);
        return;
    }

    // log (new logger-native control plane)
    if (strncmp(cmd, "log", 3) == 0 && (cmd[3] == ' ' || cmd[3] == '\0')) {
        const char* arg = cmd + 3;
        while (*arg == ' ') arg++;

        if (*arg == '\0' || strcmp(arg, "show") == 0) {
            _scPrintLoggerSettings();
            return;
        }

        if (strncmp(arg, "level ", 6) == 0) {
            LogLevel lvl;
            if (!_scTryParseLevel(arg + 6, &lvl)) {
                _scCmdOut("[Log] level: use none|error|warn|info|debug|verbose");
                return;
            }
            Logger::instance().setLevel(lvl, true);
            _scCmdOutf("[Log] level -> %s", _scLevelName(lvl));
            return;
        }

        if (strncmp(arg, "all ", 4) == 0) {
            const char* mode = arg + 4;
            if (strcmp(mode, "on") == 0) {
                Logger::instance().setTagMask(TAG_ALL, true);
            }
            else if (strcmp(mode, "off") == 0) {
                Logger::instance().setTagMask(0, true);
            }
            else {
                _scCmdOut("[Log] all: use 'on' or 'off'");
                return;
            }
            _scPrintLoggerSettings();
            return;
        }

        if (strncmp(arg, "mask ", 5) == 0) {
            char* end = nullptr;
            uint32_t mask = strtoul(arg + 5, &end, 0);
            if (end == arg + 5 || *end != '\0') {
                _scCmdOut("[Log] mask: use 'log mask <value>', e.g. 0xFDFB7 (bits as in Logger.h)");
                return;
            }
            Logger::instance().setTagMask(mask, true);
            _scPrintLoggerSettings();
            return;
        }

        if (strncmp(arg, "tag ", 4) == 0) {
            const char* p = arg + 4;
            char tagName[16] = { 0 };
            size_t n = 0;
            while (*p != '\0' && *p != ' ' && n < sizeof(tagName) - 1) {
                tagName[n++] = *p++;
            }
            while (*p == ' ') p++;

            uint32_t tag = 0;
            if (!_scTryGetTagByName(tagName, &tag)) {
                _scCmdOutf("[Log] unknown tag: '%s'", tagName);
                return;
            }
            if (strcmp(p, "on") == 0) {
                Logger::instance().setTagEnabled(tag, true, true);
            }
            else if (strcmp(p, "off") == 0) {
                Logger::instance().setTagEnabled(tag, false, true);
            }
            else {
                _scCmdOut("[Log] tag: use 'log tag <name> <on|off>'");
                return;
            }
            _scCmdOutf("[Log] tag %s -> %s", tagName, p);
            return;
        }

        _scCmdOut("[Log] usage: 'log', 'log level <...>', 'log tag <name> <on|off>', 'log mask <value>', 'log all <on|off>'");
        return;
    }

    // debug alias (compatibility)
    if (strncmp(cmd, "debug", 5) == 0) {
        const char* arg = cmd + 5;
        while (*arg == ' ') arg++;

        if (*arg == '\0') {
            _scPrintLoggerSettings();
            return;
        }
        if (strcmp(arg, "off") == 0) {
            Logger::instance().setTagMask(0, true);
            _scCmdOut("[Log] alias 'debug off' applied (preferred: 'log all off')");
            return;
        }
        if (strcmp(arg, "all") == 0) {
            Logger::instance().setTagMask(TAG_ALL, true);
            _scCmdOut("[Log] alias 'debug all' applied (preferred: 'log all on')");
            return;
        }

        uint32_t tag = 0;
        if (!_scTryGetTagByName(arg, &tag)) {
            // compatibility alias map
            if (strcmp(arg, "js") == 0) tag = TAG_JOYSTICK;
            else if (strcmp(arg, "buttons") == 0) tag = TAG_BUTTON;
            else if (strcmp(arg, "proto") == 0) tag = TAG_TX;
            else if (strcmp(arg, "telemetry") == 0) tag = TAG_TELEMETRY;
            else if (strcmp(arg, "ble") == 0) tag = TAG_BLE;
            else if (strcmp(arg, "state") == 0 || strcmp(arg, "heartbeat") == 0) tag = TAG_SUPERVISOR;
            else if (strcmp(arg, "motor") == 0) tag = TAG_MOTOR;
            else if (strcmp(arg, "auth") == 0) tag = TAG_AUTH;
        }

        if (tag == 0) {
            _scCmdOutf("[Log] unknown alias tag: '%s'", arg);
            _scCmdOut("[Log] Use 'log' to list supported tag names.");
            return;
        }

        bool currentlyEnabled = Logger::instance().isTagEnabled(tag);
        Logger::instance().setTagEnabled(tag, !currentlyEnabled, true);
        _scCmdOut("[Log] alias toggled tag (preferred: 'log tag <name> <on|off>')");
        return;
    }

    // txstats [reset]
    if (strcmp(cmd, "txstats") == 0) {
        blePrintTxStats();
        return;
    }
    if (strcmp(cmd, "txstats reset") == 0) {
        bleResetTxStats();
        _scCmdOut("[TX] Counters reset");
        return;
    }

    // log show | log stop <on|off> | log stop every <N>
    if (strcmp(cmd, "log show") == 0) {
        _scCmdOutf("[Log] stop=%s every=%u",
            bleGetMotorStopLogEnabled() ? "ON" : "off",
            (unsigned)bleGetMotorStopLogEvery());
        return;
    }
    if (strncmp(cmd, "log stop ", 9) == 0) {
        const char* arg = cmd + 9;
        if (strcmp(arg, "on") == 0) {
            bleSetMotorStopLogEnabled(true);
            _scCmdOutf("[Log] STOP lines enabled (every=%u)",
                (unsigned)bleGetMotorStopLogEvery());
            return;
        }
        if (strcmp(arg, "off") == 0) {
            bleSetMotorStopLogEnabled(false);
            _scCmdOut("[Log] STOP lines disabled");
            return;
        }
        if (strncmp(arg, "every ", 6) == 0) {
            int n = atoi(arg + 6);
            if (n <= 0) n = 1;
            bleSetMotorStopLogEvery((uint16_t)n);
            _scCmdOutf("[Log] STOP throttle -> every %u line(s)", (unsigned)bleGetMotorStopLogEvery());
            return;
        }
        _scCmdOut("log stop: use 'on', 'off', or 'every <N>'");
        return;
    }

    // js (one-shot snapshot)
    if (strcmp(cmd, "js") == 0) {
        _scPrintJs();
        return;
    }

    if (strcmp(cmd, "pinmap") == 0 || strncmp(cmd, "pinmap ", 7) == 0) {
        const char* arg = cmd + 6;
        while (*arg == ' ') arg++;
        if (*arg == '\0' || strcmp(arg, "show") == 0) {
            pinmapPrint();
        }
        else if (strncmp(arg, "btn ", 4) == 0) {
            pinmapSet(arg + 4, true);
        }
        else if (strncmp(arg, "led ", 4) == 0) {
            pinmapSet(arg + 4, false);
        }
        else if (strncmp(arg, "buzzer ", 7) == 0) {
            pinmapSetBuzzer(arg + 7);
        }
        else if (strcmp(arg, "free") == 0) {
            pinmapPrintFree();
        }
        else if (strcmp(arg, "save") == 0) {
            pinmapSaveStaged();
        }
        else if (strcmp(arg, "discard") == 0) {
            pinmapDiscard();
        }
        else if (strcmp(arg, "reset") == 0) {
            pinmapReset();
        }
        else if (strcmp(arg, "learn") == 0 || strncmp(arg, "learn ", 6) == 0) {
            const char* what = arg + 5;
            while (*what == ' ') what++;
            bool doBtn  = (*what == '\0' || strcmp(what, "btn") == 0);
            bool doLed  = (*what == '\0' || strcmp(what, "led") == 0);
            bool doBuzz = (*what == '\0' || strcmp(what, "buzzer") == 0);
            if (!doBtn && !doLed && !doBuzz) {
                _scCmdOut("[Pinmap] use: pinmap learn [btn|led|buzzer]");
                return;
            }
            // The wizard blocks loop(); no wheel link may exist while it runs.
            if (!ctx.supervisor || !ctx.supervisor->isConnectHeld()
                || ctx.supervisor->getState() != SUPERVISOR_DISCONNECTED || bleAnyConnected()) {
                _scCmdOut("[Pinmap] run 'scan off' first and wait for DISCONNECTED");
                return;
            }
            pinmapLearn(doBtn, doLed, doBuzz);
        }
        else {
            _scCmdOut("[Pinmap] use: pinmap [show|free|btn|led|buzzer|save|discard|learn|reset]");
        }
        return;
    }

    // buttons (debug hardware state)
    if (strcmp(cmd, "buttons") == 0) {
        buttonsPrintDebug();
        return;
    }

    // ble
    if (strcmp(cmd, "ble") == 0) {
        _scPrintBle();
        return;
    }

    // assist <0|1|2>
    if (strncmp(cmd, "assist ", 7) == 0) {
        int lvl = atoi(cmd + 7);
        if (lvl < 0 || lvl >= ASSIST_COUNT) {
            _scCmdOut("assist: invalid level  0=indoor  1=outdoor  2=learning");
            return;
        }
        if (*ctx.state == STATE_OPERATING) {
            _scCmdOut("assist: ignored - motors active, stop first");
            return;
        }
        *ctx.assistLevel = (uint8_t)lvl;
        nvsSaveAssistLevel(*ctx.assistLevel);
        ledSetAssistLevel(*ctx.assistLevel);
        bleSendAssistLevel(*ctx.assistLevel);
        _scCmdOutf("Assist -> %s (persisted to NVS)", assistConfigs[*ctx.assistLevel].name);
        return;
    }

    // speed [2.0-8.5]  -- show or set normal-mode max speed in km/h
    if (strcmp(cmd, "speed") == 0 || strncmp(cmd, "speed ", 6) == 0) {
        if (!ctx.mapperCfg) {
            _scCmdOut("speed: mapper config not available");
            return;
        }
        if (strcmp(cmd, "speed") == 0) {
            _scCmdOutf("[Speed] Normal=%.1f km/h  Slow=%.1f km/h  Fast=%.1f km/h",
                _scPctToKmh(ctx.mapperCfg->maxSpeedNormal),
                _scPctToKmh(ctx.mapperCfg->maxSpeedSlow),
                _scPctToKmh(ctx.mapperCfg->maxSpeedFast));
            if (ctx.mapper && ctx.mapper->isLowBatteryLimited()) {
                _scCmdOutf("[Speed] LOW BATTERY - all modes capped to %.1f km/h",
                    _scPctToKmh(ctx.mapperCfg->maxSpeedLowBattery));
            }
            _scCmdOut("[Speed] Set with: 'speed <2.0-8.5>'  (km/h, normal mode, persisted)");
            return;
        }
        const char* arg = cmd + 6;
        float kmh = atof(arg);
        if (kmh < 2.0f || kmh > 8.5f) {
            _scCmdOut("speed: value must be 2.0-8.5 km/h");
            return;
        }
        int val = _scKmhToPct(kmh);
        ctx.mapperCfg->maxSpeedNormal = val;
        // Mapper copied the config at construction; push the change through
        // or the new limit never takes effect.
        if (ctx.mapper) ctx.mapper->setConfig(*ctx.mapperCfg);
        bool saved = nvsSaveMaxSpeed((uint8_t)val);
        _scCmdOutf("[Speed] Normal mode max speed -> %.1f km/h%s",
            _scPctToKmh(val), saved ? "  (persisted to NVS)" : "  (NVS save failed - runtime only)");
        return;
    }

    // curve [0.1-5.0]  -- show or set the joystick response curve (1.0 = linear)
    if (strcmp(cmd, "curve") == 0 || strncmp(cmd, "curve ", 6) == 0) {
        if (!ctx.mapperCfg) {
            _scCmdOut("curve: mapper config not available");
            return;
        }
        if (strcmp(cmd, "curve") == 0) {
            _scCmdOutf("[Curve] %.2f  (1.0=linear, >1=softer near center)  Set with: 'curve <0.1-5.0>'",
                ctx.mapperCfg->curve);
            return;
        }
        float val = atof(cmd + 6);
        if (val < 0.1f || val > 5.0f) {
            _scCmdOut("curve: value must be 0.1-5.0");
            return;
        }
        ctx.mapperCfg->curve = val;
        if (ctx.mapper) ctx.mapper->setConfig(*ctx.mapperCfg);
        bool saved = nvsSaveCurve(val);
        _scCmdOutf("[Curve] -> %.2f%s", val, saved ? "  (persisted to NVS)" : "  (NVS save failed - runtime only)");
        return;
    }

    // ramp [0-1000]  -- show or set max speed-percent change per second (0 = disabled)
    if (strcmp(cmd, "ramp") == 0 || strncmp(cmd, "ramp ", 5) == 0) {
        if (!ctx.mapperCfg) {
            _scCmdOut("ramp: mapper config not available");
            return;
        }
        if (strcmp(cmd, "ramp") == 0) {
            _scCmdOutf("[Ramp] %.2f%%/s  (0=disabled)  Set with: 'ramp <0-1000>'", ctx.mapperCfg->rampRate);
            return;
        }
        float val = atof(cmd + 5);
        if (val < 0.0f || val > 1000.0f) {
            _scCmdOut("ramp: value must be 0-1000");
            return;
        }
        ctx.mapperCfg->rampRate = val;
        if (ctx.mapper) ctx.mapper->setConfig(*ctx.mapperCfg);
        bool saved = nvsSaveRampRate(val);
        _scCmdOutf("[Ramp] -> %.2f%%/s%s", val, saved ? "  (persisted to NVS)" : "  (NVS save failed - runtime only)");
        return;
    }

    // turnreduction [0-1]  -- show or set inner-wheel turn softening
    if (strcmp(cmd, "turnreduction") == 0 || strncmp(cmd, "turnreduction ", 14) == 0) {
        if (!ctx.mapperCfg) {
            _scCmdOut("turnreduction: mapper config not available");
            return;
        }
        if (strcmp(cmd, "turnreduction") == 0) {
            _scCmdOutf("[TurnReduction] %.2f  (0=no softening, 1=inner wheel stops)  Set with: 'turnreduction <0-1>'",
                ctx.mapperCfg->turnReduction);
            return;
        }
        float val = atof(cmd + 14);
        if (val < 0.0f || val > 1.0f) {
            _scCmdOut("turnreduction: value must be 0-1");
            return;
        }
        ctx.mapperCfg->turnReduction = val;
        if (ctx.mapper) ctx.mapper->setConfig(*ctx.mapperCfg);
        bool saved = nvsSaveTurnReduction(val);
        _scCmdOutf("[TurnReduction] -> %.2f%s", val, saved ? "  (persisted to NVS)" : "  (NVS save failed - runtime only)");
        return;
    }

    // reverse [ratio]
    if (strcmp(cmd, "reverse") == 0 || strncmp(cmd, "reverse ", 8) == 0) {
        if (!ctx.mapperCfg) {
            _scCmdOut("reverse: mapper config not available");
            return;
        }
        if (strcmp(cmd, "reverse") == 0) {
            _scCmdOutf("[Reverse] %.2f of forward speed = %.1f km/h  Set with: 'reverse <0.1-1>'",
                ctx.mapperCfg->reverseRatio,
                _scPctToKmh((int)(ctx.mapperCfg->maxSpeedNormal * ctx.mapperCfg->reverseRatio + 0.5f)));
            return;
        }
        float val = atof(cmd + 8);
        if (!(val >= 0.1f && val <= 1.0f)) {
            _scCmdOut("reverse: value must be 0.1-1 (1 = as fast as forward)");
            return;
        }
        ctx.mapperCfg->reverseRatio = val;
        if (ctx.mapper) ctx.mapper->setConfig(*ctx.mapperCfg);
        bool saved = nvsSaveReverseRatio(val);
        _scCmdOutf("[Reverse] -> %.2f%s", val, saved ? "  (persisted to NVS)" : "  (NVS save failed - runtime only)");
        return;
    }

    // feel [name]  -- apply a bundled speed/curve/ramp/turn preset
    if (strcmp(cmd, "feel") == 0 || strncmp(cmd, "feel ", 5) == 0) {
        if (!ctx.mapperCfg) {
            _scCmdOut("feel: mapper config not available");
            return;
        }
        if (strcmp(cmd, "feel") == 0) {
            _scCmdOutf("[Feel] Current: speed=%.1f km/h curve=%.2f ramp=%.2f%%/s turn=%.2f",
                _scPctToKmh(ctx.mapperCfg->maxSpeedNormal), ctx.mapperCfg->curve,
                ctx.mapperCfg->rampRate, ctx.mapperCfg->turnReduction);
            _scCmdOut("[Feel] Presets:");
            for (uint8_t i = 0; i < _scFeelPresetCount; i++) {
                const DriveFeelPreset& p = _scFeelPresets[i];
                _scCmdOutf("  %-8s speed=%.1f km/h curve=%.2f ramp=%.2f%%/s turn=%.2f",
                    p.name, _scPctToKmh(p.maxSpeedNormal), p.curve, p.rampRate, p.turnReduction);
            }
            _scCmdOut("[Feel] Apply with: 'feel <name>'  (persists all four values, shows what changes)");
            return;
        }
        const char* name = cmd + 5;
        const DriveFeelPreset* match = nullptr;
        for (uint8_t i = 0; i < _scFeelPresetCount; i++) {
            if (strcmp(_scFeelPresets[i].name, name) == 0) {
                match = &_scFeelPresets[i];
                break;
            }
        }
        if (!match) {
            _scCmdOut("feel: unknown preset - run 'feel' to list options");
            return;
        }
        // Diff against live config before overwriting it.
        float oldKmh = _scPctToKmh(ctx.mapperCfg->maxSpeedNormal);
        float newKmh = _scPctToKmh(match->maxSpeedNormal);
        _scCmdOutf("[Feel] -> %s", match->name);
        _scCmdOutf("  speed          %.1f -> %.1f km/h%s", oldKmh, newKmh,
            (oldKmh == newKmh) ? "  (unchanged)" : "");
        _scCmdOutf("  curve          %.2f -> %.2f%s", ctx.mapperCfg->curve, match->curve,
            (ctx.mapperCfg->curve == match->curve) ? "  (unchanged)" : "");
        _scCmdOutf("  ramp           %.2f -> %.2f%%/s%s", ctx.mapperCfg->rampRate, match->rampRate,
            (ctx.mapperCfg->rampRate == match->rampRate) ? "  (unchanged)" : "");
        _scCmdOutf("  turnreduction  %.2f -> %.2f%s", ctx.mapperCfg->turnReduction, match->turnReduction,
            (ctx.mapperCfg->turnReduction == match->turnReduction) ? "  (unchanged)" : "");

        ctx.mapperCfg->maxSpeedNormal = match->maxSpeedNormal;
        ctx.mapperCfg->curve = match->curve;
        ctx.mapperCfg->rampRate = match->rampRate;
        ctx.mapperCfg->turnReduction = match->turnReduction;
        if (ctx.mapper) ctx.mapper->setConfig(*ctx.mapperCfg);
        nvsSaveMaxSpeed((uint8_t)match->maxSpeedNormal);
        nvsSaveCurve(match->curve);
        nvsSaveRampRate(match->rampRate);
        nvsSaveTurnReduction(match->turnReduction);
        _scCmdOut("[Feel] Applied and persisted to NVS.");
        return;
    }

    // hillhold <on|off>
    if (strncmp(cmd, "hillhold ", 9) == 0) {
        if (*ctx.state == STATE_OPERATING) {
            _scCmdOut("hillhold: ignored - motors active");
            return;
        }
        const char* arg = cmd + 9;
        if (strcmp(arg, "on") == 0) {
            *ctx.hillHoldOn = true;
        }
        else if (strcmp(arg, "off") == 0) {
            *ctx.hillHoldOn = false;
        }
        else {
            _scCmdOut("hillhold: use 'on' or 'off'");
            return;
        }
        ledSetHillHold(*ctx.hillHoldOn);
        bleSendHillHold(*ctx.hillHoldOn);
        _scCmdOutf("HillHold -> %s", *ctx.hillHoldOn ? "ON" : "OFF");
        return;
    }

    // recal
    if (strcmp(cmd, "recal") == 0) {
        if (*ctx.state == STATE_OPERATING) {
            _scCmdOut("recal: release joystick to center before recalibrating");
            return;
        }
        _scCmdOut("Recalibrating joystick center - keep joystick at rest...");
        if (!ctx.fnRecalibrate()) {
            _scCmdOut("recal: sample rejected (stick off-center or 'cal full' outdated)");
            return;
        }
#ifndef NO_JOYSTICK
        if (joystickHasRangeCalibration()) nvsSaveJsCenter(_jsXCenter, _jsYCenter);
#endif
        if (ctx.supervisor && ctx.supervisor->isArmInhibited() && joystickHasRangeCalibration()) {
            ctx.supervisor->setArmInhibit(false);
            _scCmdOut("recal: arming unlocked");
        }
        return;
    }

    // deadzone [pct]
    if (strcmp(cmd, "deadzone") == 0 || strncmp(cmd, "deadzone ", 9) == 0) {
        if (cmd[8] == '\0') {
            _scCmdOutf("deadzone: %u%% of each side's travel", joystickGetDeadzonePct());
            return;
        }
        int v = atoi(cmd + 9);
        if (v < 3 || v > 30) {
            _scCmdOut("deadzone: use 3-30 (percent of travel)");
            return;
        }
        joystickSetDeadzonePct((uint8_t)v);
        bool saved = nvsSaveJsDeadzone((uint8_t)v);
        _scCmdOutf("deadzone: %d%% %s", v, saved ? "(persisted to NVS)" : "(NVS save failed - runtime only)");
        return;
    }

    // autoarm [on|off]
    if (strcmp(cmd, "autoarm") == 0 || strncmp(cmd, "autoarm ", 8) == 0) {
        if (!ctx.supervisor) {
            _scCmdOut("ERROR: supervisor not available");
            return;
        }
        const char* arg = cmd + 7;
        while (*arg == ' ') arg++;
        if (*arg == '\0') {
            _scCmdOutf("autoarm: %s%s", ctx.supervisor->isAutoArm() ? "on" : "off",
                ctx.supervisor->isArmInhibited() ? " (locked until 'cal full')" : "");
            return;
        }
        bool on;
        if (strcmp(arg, "on") == 0) on = true;
        else if (strcmp(arg, "off") == 0) on = false;
        else {
            _scCmdOut("autoarm: use 'autoarm on' or 'autoarm off'");
            return;
        }
        ctx.supervisor->setAutoArm(on);
        bool saved = nvsSaveAutoArm(on);
        _scCmdOutf("autoarm: %s %s (applies on next connect)", on ? "on" : "off",
            saved ? "(persisted to NVS)" : "(NVS save failed - runtime only)");
        return;
    }

    // armhold [ms]
    if (strcmp(cmd, "armhold") == 0 || strncmp(cmd, "armhold ", 8) == 0) {
        if (!ctx.armHoldMs) return;
        if (cmd[7] == '\0') {
            _scCmdOutf("armhold: %lu ms", (unsigned long)*ctx.armHoldMs);
            return;
        }
        int v = atoi(cmd + 8);
        if (v < 300 || v > 5000) {
            _scCmdOut("armhold: use 300-5000 (ms)");
            return;
        }
        *ctx.armHoldMs = (uint32_t)v;
        bool saved = nvsSaveU16("arm_hold", (uint16_t)v);
        _scCmdOutf("armhold: %d ms %s", v, saved ? "(persisted to NVS)" : "(NVS save failed - runtime only)");
        return;
    }

    // sendrate [ms]
    if (strcmp(cmd, "sendrate") == 0 || strncmp(cmd, "sendrate ", 9) == 0) {
        if (!ctx.supervisor) return;
        if (cmd[8] == '\0') {
            _scCmdOutf("sendrate: one command every %lu ms", (unsigned long)ctx.supervisor->getConfig().sendIntervalMs);
            return;
        }
        int v = atoi(cmd + 9);
        if (v < SEND_INTERVAL_MIN_MS || v > SEND_INTERVAL_MAX_MS) {
            _scCmdOutf("sendrate: use %d-%d (ms, default 200)", SEND_INTERVAL_MIN_MS, SEND_INTERVAL_MAX_MS);
            return;
        }
        ctx.supervisor->setSendIntervalMs((uint32_t)v);
        bool saved = nvsSaveU16("send_ms", (uint16_t)v);
        _scCmdOutf("sendrate: %d ms %s", v, saved ? "(persisted to NVS)" : "(NVS save failed - runtime only)");
        return;
    }

    // idledisarm [s]
    if (strcmp(cmd, "idledisarm") == 0 || strncmp(cmd, "idledisarm ", 11) == 0) {
        if (!ctx.supervisor) return;
        if (cmd[10] == '\0') {
            _scCmdOutf("idledisarm: %lu s", (unsigned long)(ctx.supervisor->getConfig().armIdleTimeoutMs / 1000));
            return;
        }
        int v = atoi(cmd + 11);
        if (v < 10 || v > 1800) {
            _scCmdOut("idledisarm: use 10-1800 (seconds)");
            return;
        }
        ctx.supervisor->setArmIdleTimeoutMs((uint32_t)v * 1000);
        bool saved = nvsSaveU16("idle_dis", (uint16_t)v);
        _scCmdOutf("idledisarm: %d s %s", v, saved ? "(persisted to NVS)" : "(NVS save failed - runtime only)");
        return;
    }

    // cal full [hold_ms]
    // Step-by-step directional calibration.  Each step: wait for deflection -> sample -> release.
    // hold_ms = sampling window per direction (default 1200 ms).
    if (strcmp(cmd, "cal full") == 0 || strncmp(cmd, "cal full ", 9) == 0) {
#ifdef NO_JOYSTICK
        _scCmdOut("cal full: built with NO_JOYSTICK");
        return;
#else
        // Cal can redefine which way is forward, so never while armed
        SupervisorState supState = ctx.supervisor ? ctx.supervisor->getState() : SUPERVISOR_DISCONNECTED;
        if (*ctx.state == STATE_OPERATING || supState == SUPERVISOR_ARMED || supState == SUPERVISOR_DRIVING) {
            _scCmdOut("cal full: disarm first");
            return;
        }
        unsigned long holdMs = 1200;
        if (strncmp(cmd, "cal full ", 9) == 0) {
            int v = atoi(cmd + 9);
            if (v >= 300 && v <= 5000) holdMs = (unsigned long)v;
        }
        _scRunFullCal(holdMs, ctx.supervisor);
        return;
#endif
    }

    // arm - transition PAIRED -> ARMED
    if (strcmp(cmd, "arm") == 0) {
        if (!ctx.supervisor) {
            _scCmdOut("ERROR: supervisor not available");
            return;
        }
        SupervisorState supState = ctx.supervisor->getState();
        if (supState != SUPERVISOR_PAIRED) {
            _scCmdOutf("arm: must be in PAIRED state (currently %s)",
                supervisorStateToString(supState));
            return;
        }
        if (!ctx.supervisor->requestArm()) {
            _scCmdOut("arm: refused - joystick not calibrated, run 'cal full' first");
            return;
        }
        _scCmdOut("Armed - center stick, then joystick + deadman to drive");
        return;
    }

    // disarm - transition ARMED/DRIVING -> PAIRED (safe stop first)
    if (strcmp(cmd, "disarm") == 0) {
        if (!ctx.supervisor) {
            _scCmdOut("ERROR: supervisor not available");
            return;
        }
        SupervisorState supState = ctx.supervisor->getState();
        if (supState != SUPERVISOR_ARMED && supState != SUPERVISOR_DRIVING) {
            _scCmdOutf("disarm: must be ARMED or DRIVING (currently %s)",
                supervisorStateToString(supState));
            return;
        }
        ctx.supervisor->requestDisarm();
        _scCmdOut("Disarmed -> PAIRED");
        return;
    }

    // fwd [speed_pct] [duration_ms]
    // bwd [speed_pct] [duration_ms]
    // Drive straight forward/backward for a fixed duration then stop.
    // Matches Python GUI "Quick Forward/Backward" for tx-packet comparison.
    // Requires ARMED state.  Loop blocks while driving (supervisor keep-alive
    // is suspended but BLE remains connected; limit <= 5 s enforced).
    if (strncmp(cmd, "fwd", 3) == 0 || strncmp(cmd, "bwd", 3) == 0) {
        if (!ctx.supervisor || !bleAnyConnected()) {
            _scCmdOut("fwd/bwd: must be connected and armed");
            return;
        }
        SupervisorState supState = ctx.supervisor->getState();
        if (supState != SUPERVISOR_ARMED && supState != SUPERVISOR_DRIVING) {
            _scCmdOutf("fwd/bwd: arm first (state=%s)", supervisorStateToString(supState));
            return;
        }
        bool isFwd = (cmd[0] == 'f');
        // Parse optional args: "fwd [speed] [ms]"
        int speed = 30, durationMs = 2000;
        const char* args = cmd + (isFwd ? 3 : 3);  // skip "fwd"/"bwd"
        while (*args == ' ') args++;
        if (*args) {
            speed = atoi(args);
            speed = constrain(speed, 1, 100);
            while (*args && *args != ' ') args++;
            while (*args == ' ') args++;
            if (*args) {
                durationMs = atoi(args);
                durationMs = constrain(durationMs, 100, 5000);
            }
        }
        // Use the same sign convention as the supervisor/mapper: both positive for
        // forward, both negative for backward.  The motor task then applies
        // "-cmd.left" for the left wheel so the wire value comes out negative
        // (M25 left-wheel protocol: negative = forward, matching Python GUI).
        float left  = isFwd ?  (float)speed : -(float)speed;
        float right = isFwd ?  (float)speed : -(float)speed;

        _scCmdOutf("[Drive] %s %d%% for %dms", isFwd ? "fwd" : "bwd", speed, durationMs);
        unsigned long end = millis() + (unsigned long)durationMs;
        while (millis() < end) {
            bleSendMotorCommand(left, right);
            delay(40);  // ~25 Hz
        }
        bleSendStop();
        _scCmdOut("[Drive] stopped");
        return;
    }

    // stop (software e-stop -> FAILSAFE state)
    if (strcmp(cmd, "stop") == 0) {
        if (ctx.supervisor) {
            _scCmdOut("Emergency stop");
            ctx.supervisor->requestEmergencyStop("serial stop command");
        }
        else {
            _scCmdOut("ERROR: supervisor not available");
        }
        return;
    }

    // reset - exit FAILSAFE state back to CONNECTING
    if (strcmp(cmd, "reset") == 0) {
        if (!ctx.supervisor) {
            _scCmdOut("ERROR: supervisor not available");
            return;
        }
        SupervisorState supState = ctx.supervisor->getState();
        if (supState != SUPERVISOR_FAILSAFE && supState != SUPERVISOR_DISCONNECTED) {
            _scCmdOut("reset: must be in FAILSAFE or DISCONNECTED state");
            return;
        }
        _scCmdOut("Clearing failsafe, reconnecting...");
        ctx.supervisor->requestReconnect();
        return;
    }

    // reconnect - force BLE reconnect
    if (strcmp(cmd, "reconnect") == 0) {
        if (!ctx.supervisor) {
            _scCmdOut("ERROR: supervisor not available");
            return;
        }
        SupervisorState supState = ctx.supervisor->getState();
        if (supState == SUPERVISOR_DRIVING) {
            _scCmdOut("reconnect: stop motors first");
            return;
        }
        if (*ctx.state == STATE_OFF) {
            _scCmdOut("reconnect: device is OFF, use 'power on' first");
            return;
        }
        _scCmdOut("Forcing reconnect...");
        ctx.supervisor->requestReconnect();
        return;
    }

    // telemetry - request fresh data from all connected wheels + print cached values
    if (strcmp(cmd, "telemetry") == 0) {
        if (!bleAnyConnected()) {
            _scCmdOut("[Telemetry] No wheels connected");
            return;
        }
        bool requestAllowed = true;
        if (ctx.supervisor) {
            SupervisorState supState = ctx.supervisor->getState();
            if (supState == SUPERVISOR_ARMED || supState == SUPERVISOR_DRIVING) {
                requestAllowed = false;
                _scCmdOutf("[Telemetry] Live request blocked in %s state (to avoid BLE write contention)",
                    supervisorStateToString(supState));
            }
        }

        if (requestAllowed) {
            // Fire async BLE requests - responses arrive via notify callbacks.
            bool sentSoc = bleRequestSOC();
            bool sentFw = bleRequestFirmwareVersion();
            bool sentOdo = bleRequestCruiseValues();
            _scCmdOutf("[Telemetry] Requests sent  SOC=%s  FW=%s  Odometer=%s",
                sentSoc ? "ok" : "fail",
                sentFw ? "ok" : "fail",
                sentOdo ? "ok" : "fail");
        }
        // Print whatever is currently in the cache
        _scCmdOut("[Telemetry] --- Cached values (from last poll) ---");
        for (int _ti = 0; _ti < WHEEL_COUNT; _ti++) {
            if (!_wheelActive(_ti)) continue;
            const char* label = (_ti == WHEEL_LEFT) ? "Left " : "Right";
            bool conn = bleIsConnected(_ti);
            char line[192];
            snprintf(line, sizeof(line), "[Telemetry]   %s: ", label);
            if (!conn) {
                strlcat(line, "not connected", sizeof(line));
                _scCmdOut(line);
                continue;
            }
            int8_t batt = bleGetBattery(_ti);
            if (batt >= 0) {
                char seg[32];
                snprintf(seg, sizeof(seg), "battery=%3d%%  ", batt);
                strlcat(line, seg, sizeof(line));
            }
            else {
                strlcat(line, "battery= --   ", sizeof(line));
            }
            uint8_t maj = 0, min = 0, patch = 0;
            if (bleGetFirmwareVersion(_ti, maj, min, patch)) {
                char seg[32];
                snprintf(seg, sizeof(seg), "FW=%d.%d.%d  ", maj, min, patch);
                strlcat(line, seg, sizeof(line));
            }
            else {
                strlcat(line, "FW=--        ", sizeof(line));
            }
            float dist = bleGetDistanceKm(_ti);
            if (dist >= 0.0f) {
                char seg[32];
                snprintf(seg, sizeof(seg), "dist=%.3f km", dist);
                strlcat(line, seg, sizeof(line));
            }
            else {
                strlcat(line, "dist=--", sizeof(line));
            }
            _scCmdOut(line);
        }
        if (requestAllowed) {
            _scCmdOut("[Telemetry] Fresh values arrive via BLE notify - run 'telemetry' again or use 'log tag telemetry on'");
        }
        else {
            _scCmdOut("[Telemetry] Cached-only output in ARMED/DRIVING. Use telemetry in PAIRED for live requests.");
        }
        return;
    }

    // disconnect - force-disconnect all wheels
    // scan [on|off] - serial-only, so state tests aren't confused by button reconnects
    if (strcmp(cmd, "scan") == 0 || strncmp(cmd, "scan ", 5) == 0) {
        if (!ctx.supervisor) {
            _scCmdOut("ERROR: supervisor not available");
            return;
        }
        const char* arg = cmd + 4;
        while (*arg == ' ') arg++;
        if (*arg == '\0') {
            _scCmdOutf("scan: %s", ctx.supervisor->isConnectHeld() ? "OFF (held)" : "ON");
            return;
        }
        if (strcmp(arg, "off") == 0) {
            if (ctx.supervisor->getState() == SUPERVISOR_DRIVING) {
                _scCmdOut("scan off: stop motors first ('stop' or release joystick)");
                return;
            }
            ctx.supervisor->setConnectHold(true);
            _scCmdOut("scan OFF: disconnecting, no reconnects until 'scan on'");
            return;
        }
        if (strcmp(arg, "on") == 0) {
            if (*ctx.state == STATE_OFF) {
                _scCmdOut("scan on: device is OFF, use 'power on' first");
                return;
            }
            ctx.supervisor->setConnectHold(false);
            _scCmdOut("scan ON: reconnecting");
            return;
        }
        _scCmdOut("scan: use 'scan', 'scan on' or 'scan off'");
        return;
    }

    if (strcmp(cmd, "disconnect") == 0) {
        if (!ctx.supervisor) {
            _scCmdOut("ERROR: supervisor not available");
            return;
        }
        SupervisorState supState = ctx.supervisor->getState();
        if (supState == SUPERVISOR_DRIVING) {
            _scCmdOut("disconnect: stop motors first ('stop' or release joystick)");
            return;
        }
        _scCmdOut("Disconnecting all wheels...");
        ctx.supervisor->requestDisconnect();
        return;
    }

    // record - BLE traffic recorder
    if (strncmp(cmd, "record", 6) == 0) {
        const char* arg = cmd + 6;
        while (*arg == ' ') arg++;

        if (strcmp(arg, "stop") == 0) {
            if (!bleRecordIsActive()) {
                _scCmdOut("record: not currently recording");
            }
            else {
                bleRecordStop();
            }
            return;
        }

        if (strcmp(arg, "dump") == 0) {
            bleRecordDump();
            return;
        }

        if (strncmp(arg, "start", 5) == 0) {
            const char* durStr = arg + 5;
            while (*durStr == ' ') durStr++;
            uint32_t dur = (*durStr != '\0') ? (uint32_t)(atoi(durStr) * 1000) : 10000;
            if (dur == 0) dur = 10000;   // guard against 'record start 0'
            if (dur > 120000) dur = 120000;  // cap at 2 minutes
            bleRecordStart(dur);
            return;
        }

        // No sub-command: show record status
        if (bleRecordIsActive()) {
            _scCmdOutf("[Record] ACTIVE  (%d entries so far, max %d)",
                (int)bleRecordEntryCount(), BLE_RECORD_MAX);
        }
        else {
            _scCmdOutf("[Record] idle  (%d entries captured)",
                (int)bleRecordEntryCount());
            _scCmdOut("[Record] Usage:");
            _scCmdOut("  record start [N]  start recording for N seconds (default 10)");
            _scCmdOut("  record stop       stop early");
            _scCmdOut("  record dump       print captured log");
        }
        return;
    }

    // power <on|off>
    if (strncmp(cmd, "power ", 6) == 0) {
        const char* arg = cmd + 6;
        if (strcmp(arg, "off") == 0) {
            if (*ctx.state == STATE_OFF) {
                _scCmdOut("power: already off");
                return;
            }
            _scCmdOut("Turning OFF (entering deep sleep)...");
            ctx.fnEnterOff();  // Never returns - enters deep sleep
        }
        else if (strcmp(arg, "on") == 0) {
            // Deep sleep means device reboots on wake, so this command only
            // makes sense during development/testing when deep sleep is disabled
            if (*ctx.state != STATE_OFF) {
                _scCmdOut("power: already on");
                return;
            }
            _scCmdOut("Note: Device uses deep sleep. Power button causes reboot.");
            _scCmdOut("This command only works if deep sleep is disabled.");
        }
        else {
            _scCmdOut("power: use 'on' or 'off'");
        }
        return;
    }

#ifdef ENABLE_BATTERY_MONITOR
    // battery
    if (strcmp(cmd, "battery") == 0) {
        if (ctx.batteryPct) {
            _scCmdOutf("[Battery] %d %%", *ctx.batteryPct);
        }
        return;
    }
#endif

    // wheels - verbose per-wheel dump
    if (strcmp(cmd, "wheels") == 0) {
        _scPrintWheels();
        return;
    }

    // wheels <dual|left|right> - switch wheel mode at runtime (persisted)
    if (strncmp(cmd, "wheels ", 7) == 0) {
        const char* arg = cmd + 7;
        uint8_t mode;
        if      (strcmp(arg, "dual")  == 0) mode = WHEEL_MODE_DUAL;
        else if (strcmp(arg, "left")  == 0) mode = WHEEL_MODE_LEFT_ONLY;
        else if (strcmp(arg, "right") == 0) mode = WHEEL_MODE_RIGHT_ONLY;
        else {
            _scCmdOut("wheels: use 'dual', 'left' or 'right'");
            return;
        }
        if (*ctx.state == STATE_OPERATING) {
            _scCmdOut("wheels: ignored - motors active, stop first");
            return;
        }
        if (mode == bleGetWheelMode()) {
            _scCmdOutf("wheels: already %s", bleWheelModeName(mode));
            return;
        }
        bleSetWheelMode(mode);
        if (nvsSaveWheelMode(mode)) {
            _scCmdOutf("Wheel mode -> %s (persisted to NVS)", bleWheelModeName(mode));
        }
        else {
            _scCmdOutf("Wheel mode -> %s (NVS save failed - runtime only)", bleWheelModeName(mode));
        }
        if (ctx.supervisor) {
            _scCmdOut("Reconnecting to apply...");
            ctx.supervisor->requestReconnect();
        }
        return;
    }

    // sysinfo
    if (strcmp(cmd, "sysinfo") == 0) {
        _scPrintSysInfo();
        return;
    }

    // autoreconnect <on|off>
    if (strncmp(cmd, "autoreconnect ", 14) == 0) {
        const char* arg = cmd + 14;
        if (strcmp(arg, "on") == 0) {
            bleSetAutoReconnect(true);
        }
        else if (strcmp(arg, "off") == 0) {
            bleSetAutoReconnect(false);
        }
        else {
            _scCmdOut("autoreconnect: use 'on' or 'off'");
        }
        return;
    }

    // setmac <left|right> <XX:XX:XX:XX:XX:XX>
    if (strncmp(cmd, "setmac ", 7) == 0) {
        const char* rest = cmd + 7;
        int idx = -1;
        if (strncmp(rest, "left ", 5) == 0) { idx = WHEEL_LEFT;  rest += 5; }
        else if (strncmp(rest, "right ", 6) == 0) { idx = WHEEL_RIGHT; rest += 6; }
        if (idx < 0) {
            _scCmdOut("setmac: setmac left <MAC>  or  setmac right <MAC>");
            return;
        }
        if (strlen(rest) != 17) {
            _scCmdOut("setmac: MAC must be XX:XX:XX:XX:XX:XX (17 chars)");
            return;
        }
        if (*ctx.state == STATE_OPERATING) {
            _scCmdOut("setmac: stop motors first");
            return;
        }
        bleSetMac(idx, rest);
        if (nvsSaveMac(idx, rest)) {
            _scCmdOut("setmac: saved to NVS (survives reboot)");
        }
        else {
            _scCmdOut("setmac: WARNING - NVS save failed; change is runtime-only");
        }
        return;
    }

    // setkey <left|right> <32 hex chars, no spaces>
    if (strncmp(cmd, "setkey ", 7) == 0) {
        const char* rest = cmd + 7;
        int idx = -1;
        if (strncmp(rest, "left ", 5) == 0) { idx = WHEEL_LEFT;  rest += 5; }
        else if (strncmp(rest, "right ", 6) == 0) { idx = WHEEL_RIGHT; rest += 6; }
        if (idx < 0) {
            _scCmdOut("setkey: setkey left <32hex>  or  setkey right <32hex>");
            return;
        }
        uint8_t newKey[16];
        if (!_scParseHex16(rest, newKey)) {
            _scCmdOut("setkey: key must be exactly 32 hex chars, no spaces/colons");
            return;
        }
        bleSetKey(idx, newKey);
        if (nvsSaveKey(idx, newKey)) {
            _scCmdOut("setkey: saved to NVS (survives reboot)");
        }
        else {
            _scCmdOut("setkey: WARNING - NVS save failed; change is runtime-only");
        }
        return;
    }

    // config show / config reset / config source <env|default>
    if (strncmp(cmd, "config", 6) == 0) {
        const char* arg = cmd + 6;
        while (*arg == ' ') arg++;
        if (strcmp(arg, "show") == 0 || *arg == '\0') {
            // nvsLoad* fills the effective value (NVS or fallback profile), same path as boot.
            char    activeLmac[18] = {0}, activeRmac[18] = {0};
            uint8_t activeLkey[16] = {0}, activeRkey[16] = {0};
            uint8_t nvsAssist = 0;
            bool lmacNvs   = nvsLoadMac(WHEEL_LEFT,  activeLmac, sizeof(activeLmac));
            bool rmacNvs   = nvsLoadMac(WHEEL_RIGHT, activeRmac, sizeof(activeRmac));
            bool lkeyNvs   = nvsLoadKey(WHEEL_LEFT,  activeLkey);
            bool rkeyNvs   = nvsLoadKey(WHEEL_RIGHT, activeRkey);
            bool assistNvs = nvsLoadAssistLevel(&nvsAssist);
            uint8_t activeAssist = assistNvs ? nvsAssist : (ctx.assistLevel ? *ctx.assistLevel : 0);
            const char* fb = nvsCredFallbackName();

            const char* lmacSrc   = lmacNvs   ? "NVS" : fb;
            const char* rmacSrc   = rmacNvs   ? "NVS" : fb;
            const char* lkeySrc   = lkeyNvs   ? "NVS" : fb;
            const char* rkeySrc   = rkeyNvs   ? "NVS" : fb;
            const char* assistSrc = assistNvs ? "NVS" : "default";

            char lkeyHex[16] = {0}, rkeyHex[16] = {0};
            snprintf(lkeyHex, sizeof(lkeyHex), "%02x%02x..%02x%02x",
                activeLkey[0], activeLkey[1], activeLkey[14], activeLkey[15]);
            snprintf(rkeyHex, sizeof(rkeyHex), "%02x%02x..%02x%02x",
                activeRkey[0], activeRkey[1], activeRkey[14], activeRkey[15]);
            const char* assistName = (activeAssist < ASSIST_COUNT) ? assistConfigs[activeAssist].name : "?";

            char activeSourceName[16] = {0};
            bool srcSaved = nvsLoadActiveSource(activeSourceName, sizeof(activeSourceName));
            const char* activeSource;
            if (lmacNvs || rmacNvs || lkeyNvs || rkeyNvs) {
                activeSource = (srcSaved && strcmp(activeSourceName, "env") == 0)
                    ? "env (copied to NVS)" : "custom (NVS override)";
            }
            else {
                activeSource = fb;
            }

            // What BLE actually dials can lag behind NVS until the next reconnect.
            char liveL[18] = {0}, liveR[18] = {0};
            bool haveL = bleGetMac(WHEEL_LEFT,  liveL, sizeof(liveL));
            bool haveR = bleGetMac(WHEEL_RIGHT, liveR, sizeof(liveR));
            bool liveMismatch = (haveL && strcasecmp(liveL, activeLmac) != 0) ||
                                (haveR && strcasecmp(liveR, activeRmac) != 0);

            _scCmdOut("[Config] --- Active Credential Source ---");
            _scCmdOutf("[Config] Selected   : %s", activeSource);
            _scCmdOutf("[Config] Left  MAC  : %-17s  [%s]", activeLmac,  lmacSrc);
            _scCmdOutf("[Config] Right MAC  : %-17s  [%s]", activeRmac,  rmacSrc);
            _scCmdOutf("[Config] Left  Key  : %s  [%s]", lkeyHex, lkeySrc);
            _scCmdOutf("[Config] Right Key  : %s  [%s]", rkeyHex, rkeySrc);
            _scCmdOutf("[Config] Assist     : %s (%u)  [%s]", assistName, activeAssist, assistSrc);
            _scCmdOutf("[Config] Available  : env=%s  default=YES",
                _scSourceEnvAvailable ? "YES" : "no");
            if (liveMismatch) {
                _scCmdOutf("[Config] BLE in use : L=%s R=%s  (differs, run 'reconnect')", liveL, liveR);
            }
            _scCmdOut("[Config] Switch     : 'config source <env|default>'");
        }
        else if (strncmp(arg, "source ", 7) == 0) {
            const char* source = arg + 7;
            while (*source == ' ') source++;

            if (*ctx.state == STATE_OPERATING) {
                _scCmdOut("[Config] source: stop motors first");
                return;
            }

            if (strcmp(source, "env") == 0) {
                if (!_scSourceEnvAvailable) {
                    _scCmdOut("[Config] Source 'env' is not available in this build.");
                    _scCmdOut("[Config] Provide M25_* values in .env and rebuild.");
                    return;
                }

                bool ok = true;
                ok &= nvsSaveMac(WHEEL_LEFT, _scSourceEnvLeftMac);
                ok &= nvsSaveMac(WHEEL_RIGHT, _scSourceEnvRightMac);
                ok &= nvsSaveKey(WHEEL_LEFT, _scSourceEnvLeftKey);
                ok &= nvsSaveKey(WHEEL_RIGHT, _scSourceEnvRightKey);
                nvsSaveActiveSource("env");

                _scApplySource(
                    _scSourceEnvLeftMac, _scSourceEnvRightMac,
                    _scSourceEnvLeftKey, _scSourceEnvRightKey,
                    ctx
                );

                if (ok) {
                    _scCmdOut("[Config] Source 'env': saved to NVS and applied.");
                }
                else {
                    _scCmdOut("[Config] Source 'env': applied, but NVS save failed (runtime-only).");
                }
                _scCmdOut("[Config] Reconnect requested.");
            }
            else if (strcmp(source, "default") == 0) {
                nvsClearAll();
                nvsSaveActiveSource("default");
                _scApplySource(
                    _scSourceDefaultLeftMac, _scSourceDefaultRightMac,
                    _scSourceDefaultLeftKey, _scSourceDefaultRightKey,
                    ctx
                );
                _scCmdOut("[Config] Source 'default': NVS cleared, build defaults applied.");
                _scCmdOut("[Config] Reconnect requested.");
            }
            else {
                _scCmdOut("config source: use 'env' or 'default'");
            }
        }
        else if (strcmp(arg, "reset") == 0) {
            nvsClearAll();
            _scCmdOut("[Config] NVS cleared. Build defaults active on next boot.");
            _scCmdOut("[Config] Restart to apply ('restart' command).");
        }
        else {
            _scCmdOut("config: use 'config show', 'config reset', or 'config source <env|default>'");
        }
        return;
    }

    // logfile [dump|clear]
    if (strcmp(cmd, "logfile") == 0 || strncmp(cmd, "logfile ", 8) == 0) {
        const char* arg = cmd + 7;
        while (*arg == ' ') arg++;
        if (strcmp(arg, "dump") == 0) {
            eventLogDump();
        }
        else if (strcmp(arg, "clear") == 0) {
            eventLogClear();
            _scCmdOut("logfile: cleared");
        }
        else {
            size_t cur, old, freeB;
            uint16_t boot;
            eventLogStatus(&cur, &old, &freeB, &boot);
            _scCmdOutf("logfile: boot #%u  current %u B  old %u B  free %u B  ('logfile dump' / 'logfile clear')",
                boot, (unsigned)cur, (unsigned)old, (unsigned)freeB);
        }
        return;
    }

    // selftest - schedule the hardware self-test for next boot
    if (strcmp(cmd, "selftest") == 0) {
        bool saved = nvsSaveSelfTestDone(false);
        _scCmdOut(saved ? "selftest: runs on next boot ('restart' to start it now)"
                        : "selftest: NVS save failed");
        return;
    }

    // restart
    if (strcmp(cmd, "restart") == 0) {
        _scCmdOut("Restarting ESP32...");
        delay(200);
        ESP.restart();
        return;
    }

    _scCmdOutf("Unknown: '%s'  (type 'help')", cmd);
}

// ---------------------------------------------------------------------------
// Live joystick output timer
// ---------------------------------------------------------------------------
static uint32_t _scLastJsMs = 0;
#define SC_JS_INTERVAL_MS 200   // ~5 Hz

// ---------------------------------------------------------------------------
// Public API
// ---------------------------------------------------------------------------

/*  Call once at the end of setup().  Prints the ready banner. */
inline void serialInit(const SerialContext& ctx) {
    (void)ctx;
    _scCmdOut("[Serial] Ready - type 'help' for commands");
}

/*  Call every loop() iteration.  Handles input parsing and live output. */
inline void serialTick(const SerialContext& ctx) {

    // --- Accumulate incoming characters into a line buffer ---
    while (Serial.available() > 0) {
        char c = (char)Serial.read();
        if (c == '\r') continue;   // discard CR  (handles CRLF line endings)
        if (c == '\n') {
            if (_scBufLen > 0) {
                _scBuf[_scBufLen] = '\0';

                // Trim leading whitespace
                char* start = _scBuf;
                while (*start == ' ') start++;

                // Trim trailing whitespace
                char* end = start + (int)strlen(start) - 1;
                while (end > start && (*end == ' ' || *end == '\r')) {
                    *end-- = '\0';
                }

                if (*start != '\0') {
                    _scCmdOutf("> %s", start);   // echo
                    _scDispatch(start, ctx);
                }
                _scBufLen = 0;
            }
        }
        else {
            if (_scBufLen < (uint8_t)(sizeof(_scBuf) - 1)) {
                _scBuf[_scBufLen++] = c;
            }
            // overflow: silently drop characters beyond the buffer
        }
    }

    // --- Live joystick stream (logger tag) ---
    if (LOG_SHOULD_LOG(LogLevel::DEBUG, TAG_JOYSTICK) &&
        (millis() - _scLastJsMs >= SC_JS_INTERVAL_MS)) {
        _scLastJsMs = millis();
        _scPrintJs();
    }
}

#endif // SERIAL_COMMANDS_H
