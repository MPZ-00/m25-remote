#!/usr/bin/env python3
"""Condense a remote serial log (or a chat export containing one) to a short summary.

    python tools/analyze_log.py session.log
    python tools/analyze_log.py session.log --elf .pio/build/esp32dev/firmware.elf

Drops captures pasted twice, splits by boot, groups failed connects per wheel,
collapses repeated lines (first occurrence is shown) and flags known problems. MACs are shortened to the last two bytes.
--elf decodes crash backtraces; it must be the build that was running.
"""
import argparse
import re
import subprocess
import sys
from collections import Counter
from pathlib import Path

STATUS = {
    133: "GATT open failed",
    255: "link dropped while still connecting",
}
GROUP_GAP_S = 5.0
LINK_EVENT = re.compile(r"\b(Left|Right) wheel(: connect failed after|: link lost after| ready in)")
FAST_FAIL_S = 5.0  # an absent wheel only fails after about 30 s

TIMED = re.compile(r"^\[\s*(\d+)\]\[([EWIDV])\]\[([^\]]+)\]\s*(.*)")
TAGGED = re.compile(r"^\[([EWIDV])\]\[(\w+)\]\s*(.*)")
FAILED = re.compile(r"Connection failed to ([0-9a-f:]{17}), status=(\d+)", re.I)
MAC = re.compile(r"\b(?:[0-9a-f]{2}:){4}([0-9a-f]{2}:[0-9a-f]{2})\b", re.I)
KEY = re.compile(r"\b[0-9a-f]{32}\b", re.I)
PORT = re.compile(r"^-{4} (Opened|Closed)")
MONITOR_TIME = re.compile(r"^\d\d:\d\d:\d\d\.\d{3}\s+")  # pio monitor "time" filter
VARIABLE = re.compile(r"\b[0-9A-F]{2}(?: [0-9A-F]{2})+\b|0x[0-9a-fA-F]+|\d+")
BOOT = re.compile(r"^rst:0x|M25 Remote Control \S+ starting")


def is_log_line(s):
    return bool(TIMED.match(s) or TAGGED.match(s) or PORT.match(s) or BOOT.search(s)
                or s.startswith(("assert failed", "Backtrace:", "Guru Meditation", "Rebooting")))


def captures(text):
    """Fenced blocks if there are any, else the whole file; without blocks contained in another."""
    blocks = re.findall(r"^```[^\n]*\n(.*?)^```", text, re.S | re.M) or [text]
    caps = []
    for b in blocks:
        lines = [MONITOR_TIME.sub("", l.strip().strip("'").strip()) for l in b.splitlines()]
        lines = [l for l in lines if is_log_line(l)]
        if lines:
            caps.append(lines)
    keep = []
    for i, c in enumerate(caps):
        # timestamped lines are unique enough to identify a re-pasted capture
        stamps = {l for l in c if TIMED.match(l)}
        dup = stamps and any(
            stamps <= set(o) and (len(o) > len(c) or j < i)
            for j, o in enumerate(caps) if j != i)
        if not dup:
            keep.append(c)
    return keep, len(caps) - len(keep)


def split_boots(lines):
    boots, cur, last_ms = [], [], -1
    for l in lines:
        m = TIMED.match(l)
        ms = int(m.group(1)) if m else None
        new = (ms is not None and ms < last_ms) or l.startswith("rst:0x") \
            or ("starting..." in l and not any(x.startswith("rst:0x") for x in cur[-3:]))
        if new and cur:
            boots.append(cur)
            cur, last_ms = [], -1
        cur.append(l)
        if ms is not None:
            last_ms = ms
    if cur:
        boots.append(cur)
    return boots


def mask(s):
    return KEY.sub("<key>", MAC.sub(r"..\1", s))


def groups(times):
    out = []
    for t in times:
        if out and t - out[-1][-1] <= GROUP_GAP_S:
            out[-1].append(t)
        else:
            out.append([t])
    return out


def decode(backtrace, elf):
    tool = next(Path.home().glob(".platformio/packages/toolchain-xtensa-esp*/bin/xtensa-esp32-elf-addr2line*"), None)
    if not tool:
        return ["addr2line not found in ~/.platformio"]
    addrs = re.findall(r"(0x4[0-9a-f]{7}):", backtrace)
    r = subprocess.run([str(tool), "-pfiaC", "-e", elf, *addrs], capture_output=True, text=True)
    return [re.sub(r" at .*[/\\]", " at ", l) for l in (r.stdout or r.stderr).splitlines()]


def report_boot(n, lines, elf, max_messages):
    fails, fail_kinds, connects, other = {}, {}, [], Counter()
    order, crash, findings, events = [], [], [], []
    for l in lines:
        m = TIMED.match(l)
        t = int(m.group(1)) / 1000 if m else None
        f = FAILED.search(l)
        if f:
            mac = f.group(1).lower()[-5:]
            fails.setdefault(mac, []).append(t)
            fail_kinds.setdefault(mac, Counter())[int(f.group(2))] += 1
            continue
        if "gattClientEventHandler(): Failed to connect" in l:
            continue  # always paired with the "Connection failed" line
        if "retrieveDescriptors()" in l:
            if not connects or t - connects[-1] > 1:
                connects.append(t)
            continue
        if l.startswith(("assert failed", "Guru Meditation", "Backtrace:")):
            crash.append(l)
            continue
        body = mask(f"[{m.group(2)}][{m.group(3)}] {m.group(4)}" if m else l)
        if LINK_EVENT.search(body):
            shape = VARIABLE.sub("#", body)
            if events and events[-1][1] == shape:
                events[-1][3] += 1
            else:
                events.append([t, shape, body, 1])
            continue
        shape = VARIABLE.sub("#", body)  # same message with other numbers counts as a repeat
        if shape not in other:
            order.append((shape, body))
        other[shape] += 1

    print(f"\n=== Boot {n} ===")
    for t in connects:
        print(f"  {t:7.1f}s  wheel link up (descriptor warning, harmless)")
    for t, _, body, count in events:
        stamp = f"{t:7.1f}s" if t is not None else " " * 8
        print(f"  {stamp}  {body}" + (f"  ({count}x in a row)" if count > 1 else ""))
    for mac, times in fails.items():
        kinds = ", ".join(f"{c}x {k} ({STATUS.get(k, 'unknown')})" for k, c in fail_kinds[mac].most_common())
        print(f"  wheel ..{mac}: {len(times)} failed connects, {times[0]:.1f}s to {times[-1]:.1f}s")
        print(f"      {kinds}")
        for g in groups(times):
            print(f"      {g[0]:7.1f}s .. {g[-1]:7.1f}s  {len(g)} attempts")
        before = [c for c in connects if c < times[0]]
        if before and times[0] - before[-1] > 30:
            findings.append(f"..{mac} failed first {times[0] - before[-1]:.0f}s after the last link came up")
        gaps = sorted(b - a for a, b in zip(times, times[1:]))
        if len(gaps) >= 3:
            mid = gaps[len(gaps) // 2]
            why = "wheel is reachable but the connect is refused or lost" if mid < FAST_FAIL_S \
                else "wheel off, out of range or wrong MAC"
            findings.append(f"..{mac} fails every {mid:.0f}s: probably {why}")
        if len(times) > 10 and not [c for c in connects if c > times[-1]]:
            findings.append(f"..{mac} never came back in this boot; retries did not help")
    if order:
        print("  messages:")
        for shape, b in order[:max_messages]:
            print(f"    {other[shape]:4d}x {b}" if other[shape] > 1 else f"          {b}")
        if len(order) > max_messages:
            print(f"          ... {len(order) - max_messages} more kinds (--max-messages)")
    for l in crash:
        print(f"  CRASH {l[:150]}")
        if elf and l.startswith("Backtrace:"):
            for d in decode(l, elf):
                print(f"        {d}")
    if any("xTaskPriorityDisinherit" in l for l in crash):
        findings.append("crash matches the onDisconnect mutex bug fixed in 018a9a0; update the firmware")
    text = "\n".join(lines)
    if fails and "[BLE]" not in text:
        findings.append("no [BLE] lines: tag is muted, run 'log tag ble on'")
    z = re.search(r"Boot ADC probe: X=(\d+) Y=(\d+)", text)
    if z:
        for axis, v in zip("XY", z.groups()):
            if int(v) < 20:
                findings.append(f"joystick {axis} pin reads {v} at rest: broken wire or no signal")
    for f in findings:
        print(f"  >> {f}")


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("files", nargs="+")
    p.add_argument("--elf", help="firmware.elf of the running build, decodes backtraces")
    p.add_argument("--max-messages", type=int, default=60, help="message kinds listed per boot")
    a = p.parse_args()
    for f in a.files:
        caps, dropped = captures(Path(f).read_text(encoding="utf-8", errors="replace"))
        print(f"{f}: {sum(map(len, caps))} log lines" + (f", {dropped} duplicate capture(s) dropped" if dropped else ""))
        n = 0
        for c in caps:
            for boot in split_boots(c):
                n += 1
                report_boot(n, boot, a.elf, a.max_messages)


if __name__ == "__main__":
    sys.stdout.reconfigure(encoding="utf-8")
    main()
