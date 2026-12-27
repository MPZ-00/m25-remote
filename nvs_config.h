/*
 * nvs_config.h - Non-volatile storage for per-device wheel configuration.
 *
 * Wheel MACs and AES keys are stored in the ESP32 NVS (flash) under the
 * "m25cfg" namespace using the Arduino Preferences library.
 *
 * Without an NVS value the .env profile (ENV_*, injected by load_env.py) is
 * used, or device_config.h defaults if .env is absent or 'config source
 * default' was selected.
 *
 * Usage in setup():
 *   char lmac[18], rmac[18];
 *   uint8_t lkey[16], rkey[16];
 *   nvsLoadMac(WHEEL_LEFT,  lmac, sizeof(lmac));
 *   nvsLoadMac(WHEEL_RIGHT, rmac, sizeof(rmac));
 *   nvsLoadKey(WHEEL_LEFT,  lkey);
 *   nvsLoadKey(WHEEL_RIGHT, rkey);
 *   nvsLoadAssistLevel(&assistLevel);   // load before first ledSetAssistLevel()
 *   supervisor.requestConnect(lmac, rmac, lkey, rkey);
 *
 * Serial commands (wired in serial_commands.h):
 *   config show               Print MACs, keys, and assist level (NVS vs compiled default)
 *   config reset              Clear NVS; compiled defaults take effect on reboot
 *   setmac left  <MAC>        Change + persist left  wheel MAC
 *   setmac right <MAC>        Change + persist right wheel MAC
 *   setkey left  <32hex>      Change + persist left  wheel AES key
 *   setkey right <32hex>      Change + persist right wheel AES key
 *   assist <0|1|2>            Change assist level + persist (survives reboot)
 */

#ifndef NVS_CONFIG_H
#define NVS_CONFIG_H

#include <Arduino.h>
#include <Preferences.h>
#include "device_config.h"
#include "m25_ble.h"   // WHEEL_LEFT / WHEEL_RIGHT
#include "Logger.h"

#define NVS_NAMESPACE "m25cfg"

// load_env.py injects ENV_* only when all four .env values are valid.
#ifndef ENV_PROFILE_AVAILABLE
#define ENV_PROFILE_AVAILABLE 0
#endif
#ifndef ENV_LEFT_WHEEL_MAC
#define ENV_LEFT_WHEEL_MAC LEFT_WHEEL_MAC
#endif
#ifndef ENV_RIGHT_WHEEL_MAC
#define ENV_RIGHT_WHEEL_MAC RIGHT_WHEEL_MAC
#endif
#ifndef ENV_ENCRYPTION_KEY_LEFT
#define ENV_ENCRYPTION_KEY_LEFT ENCRYPTION_KEY_LEFT
#endif
#ifndef ENV_ENCRYPTION_KEY_RIGHT
#define ENV_ENCRYPTION_KEY_RIGHT ENCRYPTION_KEY_RIGHT
#endif

// ---------------------------------------------------------------------------
// Compiled-in credential profiles used when NVS holds no per-wheel value.
// ---------------------------------------------------------------------------
static const char    _nvsDfltLMac[]  = LEFT_WHEEL_MAC;
static const char    _nvsDfltRMac[]  = RIGHT_WHEEL_MAC;
static const uint8_t _nvsDfltLKey[]  = ENCRYPTION_KEY_LEFT;
static const uint8_t _nvsDfltRKey[]  = ENCRYPTION_KEY_RIGHT;
static const char    _nvsEnvLMac[]   = ENV_LEFT_WHEEL_MAC;
static const char    _nvsEnvRMac[]   = ENV_RIGHT_WHEEL_MAC;
static const uint8_t _nvsEnvLKey[]   = ENV_ENCRYPTION_KEY_LEFT;
static const uint8_t _nvsEnvRKey[]   = ENV_ENCRYPTION_KEY_RIGHT;
static const uint8_t _nvsDfltAssist  = ASSIST_INDOOR;

// env wins over device_config.h unless 'config source default' pinned it.
inline bool _nvsEnvFallbackActive(Preferences& p) {
    if (!ENV_PROFILE_AVAILABLE) return false;
    return !p.isKey("active_src") || p.getString("active_src", "") != "default";
}

inline const char* _nvsFallbackMac(int idx, bool useEnv) {
    if (useEnv) return (idx == WHEEL_LEFT) ? _nvsEnvLMac : _nvsEnvRMac;
    return (idx == WHEEL_LEFT) ? _nvsDfltLMac : _nvsDfltRMac;
}

inline const uint8_t* _nvsFallbackKey(int idx, bool useEnv) {
    if (useEnv) return (idx == WHEEL_LEFT) ? _nvsEnvLKey : _nvsEnvRKey;
    return (idx == WHEEL_LEFT) ? _nvsDfltLKey : _nvsDfltRKey;
}

// Profile nvsLoadMac/nvsLoadKey fall back to: "env" or "default".
inline const char* nvsCredFallbackName() {
    Preferences p;
    if (!p.begin(NVS_NAMESPACE, /*readOnly=*/false)) return ENV_PROFILE_AVAILABLE ? "env" : "default";
    bool useEnv = _nvsEnvFallbackActive(p);
    p.end();
    return useEnv ? "env" : "default";
}

// ---------------------------------------------------------------------------
// Load MAC for wheel idx into buf (must be >= 18 chars).
// Returns true if an NVS value was found, false if using the compiled default.
// ---------------------------------------------------------------------------
inline bool nvsLoadMac(int idx, char* buf, size_t bufLen) {
    Preferences p;
    // Open RW so missing namespace is created silently on first boot.
    // Opening RO on a missing namespace logs noisy NOT_FOUND errors.
    if (!p.begin(NVS_NAMESPACE, /*readOnly=*/false)) {
        strlcpy(buf, _nvsFallbackMac(idx, ENV_PROFILE_AVAILABLE), bufLen);
        return false;
    }
    String val = p.getString((idx == WHEEL_LEFT) ? "lmac" : "rmac", "");
    bool useEnv = _nvsEnvFallbackActive(p);
    p.end();
    if (val.length() == 17) {
        strlcpy(buf, val.c_str(), bufLen);
        return true;
    }
    strlcpy(buf, _nvsFallbackMac(idx, useEnv), bufLen);
    return false;
}

// ---------------------------------------------------------------------------
// Load AES key for wheel idx into dest (exactly 16 bytes).
// Returns true if an NVS value was found, false if using the compiled default.
// ---------------------------------------------------------------------------
inline bool nvsLoadKey(int idx, uint8_t* dest) {
    Preferences p;
    // Open RW so missing namespace is created silently on first boot.
    if (!p.begin(NVS_NAMESPACE, /*readOnly=*/false)) {
        memcpy(dest, _nvsFallbackKey(idx, ENV_PROFILE_AVAILABLE), 16);
        return false;
    }
    const char* nvKey = (idx == WHEEL_LEFT) ? "lkey" : "rkey";
    size_t n = p.getBytesLength(nvKey);
    bool found = (n == 16) && (p.getBytes(nvKey, dest, 16) == 16);
    bool useEnv = _nvsEnvFallbackActive(p);
    p.end();
    if (!found) {
        memcpy(dest, _nvsFallbackKey(idx, useEnv), 16);
    }
    return found;
}

// ---------------------------------------------------------------------------
// Persist a MAC address (must be "XX:XX:XX:XX:XX:XX", 17 chars).
// Returns true on success.
// ---------------------------------------------------------------------------
inline bool nvsSaveMac(int idx, const char* mac) {
    Preferences p;
    if (!p.begin(NVS_NAMESPACE, /*readOnly=*/false)) return false;
    bool ok = p.putString((idx == WHEEL_LEFT) ? "lmac" : "rmac", mac) > 0;
    p.end();
    return ok;
}

// ---------------------------------------------------------------------------
// Persist a 16-byte AES key.
// Returns true on success.
// ---------------------------------------------------------------------------
inline bool nvsSaveKey(int idx, const uint8_t* key16) {
    Preferences p;
    if (!p.begin(NVS_NAMESPACE, /*readOnly=*/false)) return false;
    bool ok = p.putBytes((idx == WHEEL_LEFT) ? "lkey" : "rkey", key16, 16) == 16;
    p.end();
    return ok;
}

// ---------------------------------------------------------------------------
// Load persisted assist level into *level.
// Returns true if an NVS value was found, false if using compiled default.
// Falls back to ASSIST_INDOOR if NVS is empty or value is out of range.
// ---------------------------------------------------------------------------
inline bool nvsLoadAssistLevel(uint8_t* level) {
    Preferences p;
    if (!p.begin(NVS_NAMESPACE, /*readOnly=*/false)) {
        *level = _nvsDfltAssist;
        return false;
    }
    uint8_t val = p.getUChar("assist", 0xFF);
    p.end();
    if (val < ASSIST_COUNT) {
        *level = val;
        return true;
    }
    *level = _nvsDfltAssist;
    return false;
}

// ---------------------------------------------------------------------------
// Persist assist level (0 = Indoor, 1 = Outdoor, 2 = Learning).
// Returns true on success. Rejects values >= ASSIST_COUNT.
// ---------------------------------------------------------------------------
inline bool nvsSaveAssistLevel(uint8_t level) {
    if (level >= ASSIST_COUNT) return false;
    Preferences p;
    if (!p.begin(NVS_NAMESPACE, /*readOnly=*/false)) return false;
    bool ok = p.putUChar("assist", level) == 1;
    p.end();
    return ok;
}

// ---------------------------------------------------------------------------
// Active credential source: remembers which source was last applied via
// 'config source <env|default>'.  Empty string means not yet set.
// ---------------------------------------------------------------------------
inline bool nvsSaveActiveSource(const char* sourceName) {
    Preferences p;
    if (!p.begin(NVS_NAMESPACE, /*readOnly=*/false)) return false;
    bool ok = p.putString("active_src", sourceName) > 0;
    p.end();
    return ok;
}

// Fills buf with the source name ("env", "default", or "" if unset).
// Returns true if a value was found in NVS.
inline bool nvsLoadActiveSource(char* buf, size_t bufLen) {
    if (!buf || bufLen == 0) return false;
    Preferences p;
    if (!p.begin(NVS_NAMESPACE, /*readOnly=*/false)) {
        buf[0] = '\0';
        return false;
    }
    String val = p.getString("active_src", "");
    p.end();
    strlcpy(buf, val.c_str(), bufLen);
    return val.length() > 0;
}

// ---------------------------------------------------------------------------
// Erase all NVS config; compiled-in defaults take effect on next reboot.
// ---------------------------------------------------------------------------
inline void nvsClearAll() {
    Preferences p;
    p.begin(NVS_NAMESPACE, /*readOnly=*/false);
    p.clear();
    p.end();
}

// ---------------------------------------------------------------------------
// Max speed (normal drive mode, 0-100 percent of BLE protocol range).
// 100 = full speed as configured in the wheel profile; default build value is 60.
// ---------------------------------------------------------------------------
inline bool nvsSaveMaxSpeed(uint8_t pct) {
    if (pct > 100) return false;
    Preferences p;
    if (!p.begin(NVS_NAMESPACE, /*readOnly=*/false)) return false;
    bool ok = p.putUChar("max_speed", pct) == 1;
    p.end();
    return ok;
}

inline bool nvsSaveJsDeadzone(uint8_t pct) {
    if (pct > 100) return false;
    Preferences p;
    if (!p.begin(NVS_NAMESPACE, /*readOnly=*/false)) return false;
    bool ok = p.putUChar("js_dz", pct) == 1;
    p.end();
    return ok;
}

inline bool nvsLoadJsDeadzone(uint8_t* pct) {
    Preferences p;
    if (!p.begin(NVS_NAMESPACE, /*readOnly=*/false)) return false;
    uint8_t val = p.getUChar("js_dz", 0xFF);
    p.end();
    if (val <= 100) {
        *pct = val;
        return true;
    }
    return false;
}

inline bool nvsSaveU16(const char* key, uint16_t v) {
    Preferences p;
    if (!p.begin(NVS_NAMESPACE, /*readOnly=*/false)) return false;
    bool ok = p.putUShort(key, v) == 2;
    p.end();
    return ok;
}

inline bool nvsLoadU16(const char* key, uint16_t* v) {
    Preferences p;
    if (!p.begin(NVS_NAMESPACE, /*readOnly=*/false)) return false;
    bool found = p.isKey(key);
    if (found) *v = p.getUShort(key, 0);
    p.end();
    return found;
}

// bit0 swap X/Y, bit1 invert X, bit2 invert Y
inline bool nvsSaveJsMap(uint8_t map) {
    Preferences p;
    if (!p.begin(NVS_NAMESPACE, /*readOnly=*/false)) return false;
    bool ok = p.putUChar("js_map", map) == 1;
    p.end();
    return ok;
}

inline bool nvsLoadJsMap(uint8_t* map) {
    Preferences p;
    if (!p.begin(NVS_NAMESPACE, /*readOnly=*/false)) return false;
    uint8_t val = p.getUChar("js_map", 0xFF);
    p.end();
    if (val > 7) return false;
    *map = val;
    return true;
}

// Missing key counts as not done, so a fresh or erased board self-tests on first boot
inline bool nvsSelfTestPending() {
    Preferences p;
    if (!p.begin(NVS_NAMESPACE, /*readOnly=*/false)) return false;
    uint8_t val = p.getUChar("st_done", 0);
    p.end();
    return val != 1;
}

inline bool nvsSaveSelfTestDone(bool done) {
    Preferences p;
    if (!p.begin(NVS_NAMESPACE, /*readOnly=*/false)) return false;
    bool ok = p.putUChar("st_done", done ? 1 : 0) == 1;
    p.end();
    return ok;
}

inline bool nvsSaveAutoArm(bool enabled) {
    Preferences p;
    if (!p.begin(NVS_NAMESPACE, /*readOnly=*/false)) return false;
    bool ok = p.putUChar("auto_arm", enabled ? 1 : 0) == 1;
    p.end();
    return ok;
}

inline bool nvsLoadAutoArm(bool* enabled) {
    Preferences p;
    if (!p.begin(NVS_NAMESPACE, /*readOnly=*/false)) return false;
    uint8_t val = p.getUChar("auto_arm", 0xFF);
    p.end();
    if (val > 1) return false;
    *enabled = (val == 1);
    return true;
}

// Fills *pct with persisted value.  Returns true if NVS had a value.
inline bool nvsLoadMaxSpeed(uint8_t* pct) {
    Preferences p;
    if (!p.begin(NVS_NAMESPACE, /*readOnly=*/false)) return false;
    uint8_t val = p.getUChar("max_speed", 0xFF);
    p.end();
    if (val <= 100) {
        *pct = val;
        return true;
    }
    return false;
}

// ---------------------------------------------------------------------------
// Drive-feel tunables: curve, ramp rate, turn reduction.
// ---------------------------------------------------------------------------
inline bool nvsSaveCurve(float v) {
    Preferences p;
    if (!p.begin(NVS_NAMESPACE, /*readOnly=*/false)) return false;
    bool ok = p.putFloat("curve", v) == sizeof(float);
    p.end();
    return ok;
}

inline bool nvsLoadCurve(float* v) {
    Preferences p;
    if (!p.begin(NVS_NAMESPACE, /*readOnly=*/false)) return false;
    float val = p.getFloat("curve", -1.0f);
    p.end();
    if (val < 0.0f) return false;
    *v = val;
    return true;
}

inline bool nvsSaveRampRate(float v) {
    Preferences p;
    if (!p.begin(NVS_NAMESPACE, /*readOnly=*/false)) return false;
    bool ok = p.putFloat("ramp_rate", v) == sizeof(float);
    p.end();
    return ok;
}

inline bool nvsLoadRampRate(float* v) {
    Preferences p;
    if (!p.begin(NVS_NAMESPACE, /*readOnly=*/false)) return false;
    float val = p.getFloat("ramp_rate", -1.0f);
    p.end();
    if (val < 0.0f) return false;
    *v = val;
    return true;
}

inline bool nvsSaveTurnReduction(float v) {
    Preferences p;
    if (!p.begin(NVS_NAMESPACE, /*readOnly=*/false)) return false;
    bool ok = p.putFloat("turn_red", v) == sizeof(float);
    p.end();
    return ok;
}

inline bool nvsLoadTurnReduction(float* v) {
    Preferences p;
    if (!p.begin(NVS_NAMESPACE, /*readOnly=*/false)) return false;
    float val = p.getFloat("turn_red", -1.0f);
    p.end();
    if (val < 0.0f) return false;
    *v = val;
    return true;
}

inline bool nvsSaveReverseRatio(float v) {
    Preferences p;
    if (!p.begin(NVS_NAMESPACE, /*readOnly=*/false)) return false;
    bool ok = p.putFloat("rev_ratio", v) == sizeof(float);
    p.end();
    return ok;
}

inline bool nvsLoadReverseRatio(float* v) {
    Preferences p;
    if (!p.begin(NVS_NAMESPACE, /*readOnly=*/false)) return false;
    float val = p.getFloat("rev_ratio", -1.0f);
    p.end();
    if (!(val >= 0.1f && val <= 1.0f)) return false;
    *v = val;
    return true;
}

// Joystick rest center in logical axes, measured by 'cal full' / 'recal'
inline bool nvsSaveJsCenter(int x, int y) {
    return nvsSaveU16("js_cx", (uint16_t)x) && nvsSaveU16("js_cy", (uint16_t)y);
}

inline bool nvsLoadJsCenter(int* x, int* y) {
    uint16_t cx = 0, cy = 0;
    if (!nvsLoadU16("js_cx", &cx) || !nvsLoadU16("js_cy", &cy)) return false;
    *x = cx;
    *y = cy;
    return true;
}

// ---------------------------------------------------------------------------
// Wheel mode (WHEEL_MODE_DUAL / LEFT_ONLY / RIGHT_ONLY) - bench testing with
// a single wheel without reflashing.
// ---------------------------------------------------------------------------
inline bool nvsSaveWheelMode(uint8_t mode) {
    if (mode > WHEEL_MODE_RIGHT_ONLY) return false;
    Preferences p;
    if (!p.begin(NVS_NAMESPACE, /*readOnly=*/false)) return false;
    bool ok = p.putUChar("wheel_mode", mode) == 1;
    p.end();
    return ok;
}

// Fills *mode with persisted value.  Returns true if NVS had a valid value.
inline bool nvsLoadWheelMode(uint8_t* mode) {
    Preferences p;
    if (!p.begin(NVS_NAMESPACE, /*readOnly=*/false)) return false;
    uint8_t val = p.getUChar("wheel_mode", 0xFF);
    p.end();
    if (val <= WHEEL_MODE_RIGHT_ONLY) {
        *mode = val;
        return true;
    }
    return false;
}

// ---------------------------------------------------------------------------
// Joystick full-range calibration (actual ADC min/max per axis, 12-bit: 0-4095).
// Stored as four int16 values packed into two Bytes blobs to save NVS space.
// ---------------------------------------------------------------------------
inline bool nvsSaveJsRange(int xMin, int xMax, int yMin, int yMax) {
    Preferences p;
    if (!p.begin(NVS_NAMESPACE, /*readOnly=*/false)) return false;
    int16_t buf[4] = { (int16_t)xMin, (int16_t)xMax, (int16_t)yMin, (int16_t)yMax };
    bool ok = (p.putBytes("js_range", buf, sizeof(buf)) == sizeof(buf));
    p.end();
    return ok;
}

// Fills *xMin..*yMax.  Returns true if NVS had a valid entry.
inline bool nvsLoadJsRange(int* xMin, int* xMax, int* yMin, int* yMax) {
    Preferences p;
    if (!p.begin(NVS_NAMESPACE, /*readOnly=*/false)) return false;
    int16_t buf[4] = { 0, 4095, 0, 4095 };
    bool ok = (p.getBytes("js_range", buf, sizeof(buf)) == sizeof(buf));
    p.end();
    if (!ok) return false;
    if (xMin) *xMin = buf[0];
    if (xMax) *xMax = buf[1];
    if (yMin) *yMin = buf[2];
    if (yMax) *yMax = buf[3];
    return true;
}

// ---------------------------------------------------------------------------
// Print current effective config to Serial, noting NVS vs compiled default.
// ---------------------------------------------------------------------------
inline void nvsPrintAll() {
    char    lmac[18], rmac[18];
    uint8_t lkey[16], rkey[16];
    uint8_t assist;
    uint8_t wheelMode = WHEEL_MODE;
    bool lmacNvs   = nvsLoadMac(WHEEL_LEFT,  lmac, sizeof(lmac));
    bool rmacNvs   = nvsLoadMac(WHEEL_RIGHT, rmac, sizeof(rmac));
    bool lkeyNvs   = nvsLoadKey(WHEEL_LEFT,  lkey);
    bool rkeyNvs   = nvsLoadKey(WHEEL_RIGHT, rkey);
    bool assistNvs = nvsLoadAssistLevel(&assist);
    bool modeNvs   = nvsLoadWheelMode(&wheelMode);

    // Masked keys: reveal only first/last 2 bytes so serial logs can't leak the
    // full AES key (still enough to verify the right key is loaded).
    char lkeyHex[16];
    char rkeyHex[16];
    snprintf(lkeyHex, sizeof(lkeyHex), "%02x%02x..%02x%02x", lkey[0], lkey[1], lkey[14], lkey[15]);
    snprintf(rkeyHex, sizeof(rkeyHex), "%02x%02x..%02x%02x", rkey[0], rkey[1], rkey[14], rkey[15]);

    const char* assistName = (assist == 0) ? "Indoor" :
                             (assist == 1) ? "Outdoor" : "Learning";

    const char* fb = nvsCredFallbackName();
    LOG_INFO(TAG_CONFIG, "--- Wheel Configuration ---");
    LOG_INFO(TAG_CONFIG, "Left  MAC    : %s  (%s)", lmac, lmacNvs ? "NVS" : fb);
    LOG_INFO(TAG_CONFIG, "Right MAC    : %s  (%s)", rmac, rmacNvs ? "NVS" : fb);
    LOG_INFO(TAG_CONFIG, "Left  Key    : %s  (%s)", lkeyHex, lkeyNvs ? "NVS" : fb);
    LOG_INFO(TAG_CONFIG, "Right Key    : %s  (%s)", rkeyHex, rkeyNvs ? "NVS" : fb);
    LOG_INFO(TAG_CONFIG, "Assist level : %u (%s)  (%s)", assist, assistName,
             assistNvs ? "NVS" : "build default");
    LOG_INFO(TAG_CONFIG, "Wheel mode   : %s  (%s)", bleWheelModeName(wheelMode),
             modeNvs ? "NVS" : "build default");
    LOG_INFO(TAG_CONFIG, "Changes take effect immediately and survive reboot");
    LOG_INFO(TAG_CONFIG, "'config reset' clears NVS; build defaults restored on next boot");
}

#endif // NVS_CONFIG_H
