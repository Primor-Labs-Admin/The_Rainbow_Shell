#!/usr/bin/env python3
"""te_25d_tempos.py -- summarise the 2.5D renderer's times written by the motor with CT_25D_TEMPOS=FILE (R06/R08).

Usage (always python3 -I):  te_25d_tempos.py FILE [FILE...] [--json OUT]
Each FILE has one line per rendered 2.5D frame: "scene width scale milliseconds". Prints, per width and scale:
frames, mean, p50, p95, p99, max and the frames over 12 ms (where the adaptive scale starts stepping down),
16.67 ms (one 60 Hz frame), 33.3 ms and 50 ms; and the machine it ran on (processor, logical CPUs, system).
These are the renderer's own times, not frames per second: the game's frame also has the emulation and the
presentation. Nothing here reads or writes a picture.
"""
import json, os, platform, sys


def pct(s, q):
    if not s: return 0.0
    i = int(q * (len(s) - 1) + 0.5)
    return s[max(0, min(len(s) - 1, i))]


def processor():
    try:
        with open("/proc/cpuinfo", encoding="utf-8", errors="replace") as f:
            for line in f:
                if line.lower().startswith("model name"):
                    return line.split(":", 1)[1].strip()
    except OSError:
        pass
    return platform.processor() or platform.machine()


def main():
    args = sys.argv[1:]
    out = None
    if "--json" in args:
        i = args.index("--json"); out = args[i + 1]; del args[i:i + 2]
    if not args:
        print(__doc__); return 2
    groups = {}
    bad = 0
    for path in args:
        with open(path, encoding="utf-8", errors="replace") as f:
            for line in f:
                t = line.split()
                try:
                    scene, w, k, ms = int(t[0]), int(t[1]), int(t[2]), float(t[3])
                except (ValueError, IndexError):
                    bad += 1; continue
                groups.setdefault((w, k), []).append(ms)
    machine = {"processor": processor(), "cpus": os.cpu_count(), "system": platform.platform()}
    print("machine: %s, %s logical CPUs, %s" % (machine["processor"], machine["cpus"], machine["system"]))
    rows = []
    for (w, k), v in sorted(groups.items()):
        s = sorted(v)
        r = {"width": w, "scale": k, "frames": len(s), "mean": sum(s) / len(s), "p50": pct(s, .5), "p95": pct(s, .95),
             "p99": pct(s, .99), "max": s[-1], "over_12": sum(x > 12 for x in s), "over_16_67": sum(x > 16.667 for x in s),
             "over_33_3": sum(x > 33.333 for x in s), "over_50": sum(x > 50 for x in s)}
        rows.append(r)
        print("width %d scale %d: frames=%d mean=%.3f p50=%.3f p95=%.3f p99=%.3f max=%.3f ms  >12ms=%d >16.67ms=%d "
              ">33.3ms=%d >50ms=%d" % (w, k, r["frames"], r["mean"], r["p50"], r["p95"], r["p99"], r["max"],
                                       r["over_12"], r["over_16_67"], r["over_33_3"], r["over_50"]))
    if bad: print("unreadable lines:", bad)
    if out:
        with open(out, "w", encoding="utf-8") as f:
            json.dump({"machine": machine, "groups": rows, "unreadable": bad}, f, indent=1)
    return 0 if rows else 1


if __name__ == "__main__":
    sys.exit(main())
