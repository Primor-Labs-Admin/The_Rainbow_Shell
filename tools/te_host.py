#!/usr/bin/env python3
"""te_host.py -- Abalone-less host for the embedded motor (DEV09 tests).

Runs the native motor exactly as the Abalone does in its integrated window (TRS_EMBEDDED=1, private session
directory, TAI1 input file, TAF2 frames, optional TUI1 interface records), driven by a small script, and saves the
frames it is asked for. No ROM is read here: the motor runs from the player's prepared ct_assets.dat.

Usage (always python3 -I):
  te_host.py --motor BIN --dados DIR --sram FILE --saida DIR [--slot N | --novo] [--ui] [--env FILE] SCRIPT
SCRIPT lines:  wait S | press KEY [S] | hold KEY S | down KEY | up KEY | shot NAME | rec NAME S | gaps NAME S | mem NAME
               | tap KEY | quit
               (KEY: up down left right a b x y l r select start)
`rec NAME S` writes NAME.rec: for S seconds, every published interface record set (one JSON line per sequence number
seen, with its texts), read as fast as the session file changes -- what a player sees frame by frame, e.g. a word that
flashes in one language before another. `tap KEY` presses and releases without waiting (use it right before `rec`
or `gaps`). `gaps NAME S` writes NAME.gaps: for S seconds, the longest wait between two published frames and every
wait over 100 ms (a pause the player sees). `down KEY` / `up KEY` hold a key across other lines (walk while `gaps`
measures). `mem NAME` appends "seconds rss_kib" (the motor's resident memory, Linux /proc) to NAME.mem.
--env FILE: KEY=VALUE lines added to the motor's environment (e.g. the CT_* the Abalone sets: mods, language, voices).
Each `shot NAME` writes NAME.png (the frame), NAME.taf (the same frame as the motor sent it), NAME.tui (the interface
records, with --ui) and NAME-ui.png (the frame composed with the records by tools/tui1_ver.py; the Abalone's own drawing:
tests/abalone_capturas.sh). --env also passes the TRS_* settings in AJUSTES_TRS.
"""
import argparse, hashlib, os, shutil, struct, subprocess, sys, tempfile, time
from pathlib import Path

BITS = {"up": 16, "down": 32, "left": 64, "right": 128, "a": 256, "b": 1, "x": 512, "y": 2, "l": 1024, "r": 2048,
        "select": 4, "start": 8}
ORDER = sorted(BITS, key=lambda k: BITS[k].bit_length())          # counter i = bit i
AJUSTES_TRS = ("TRS_UI_THEME", "TRS_UI_BATALHA", "TRS_CURSOR_SEGUE", "TRS_UI_ICONES", "TRS_UI_RETRATOS")                 # TRS_* settings --env may pass (docs/MENU_BATALHA_COMPACTO.md)


class Host:
    def __init__(self, sess):
        self.sess = sess; self.level = 0; self.counters = [0] * 12

    def send(self, mask):
        rising = mask & ~self.level
        for i in range(12):
            if rising & (1 << i): self.counters[i] += 1
        pkt = b"TAI1" + struct.pack("<I", mask) + b"".join(struct.pack("<I", c) for c in self.counters) + struct.pack("<I", 0)
        assert len(pkt) == 60
        tmp = self.sess / "input.tmp"; tmp.write_bytes(pkt); os.replace(tmp, self.sess / "input")
        self.level = mask

    def press(self, key, hold=0.12):
        self.send(self.level | BITS[key]); time.sleep(hold); self.send(self.level & ~BITS[key]); time.sleep(0.25)


def rec_ui(sess, out, seconds):
    """Every distinct TUI1 sequence published during `seconds`, as JSON lines (seq, screen, texts with place and colour)."""
    import json
    ui = sess / "ui"; seen = -1; n = 0; end = time.time() + seconds
    with open(out, "w", encoding="utf-8") as o:
        while time.time() < end:
            try: raw = ui.read_bytes()
            except OSError: raw = b""
            if len(raw) >= 24 and raw[:4] == b"TUI1":
                seq, sw, sh, screen, ver, cnt = struct.unpack_from("<IHHBBH", raw, 4)
                if seq != seen:
                    seen = seq; p = 24; texts = []; icons = []; arte = []; ok = True
                    for _ in range(cnt):
                        if p + 20 > len(raw): ok = False; break
                        t, a, b, c, x, y, w, h, v1, v2, ln, _r = struct.unpack_from("<BBBBhhhhHHHH", raw, p)
                        if p + 20 + ln > len(raw): ok = False; break
                        if t == 2: texts.append([x, y, b, raw[p + 20:p + 20 + ln].decode("utf-8", "replace")])
                        elif t == 5: icons.append([x, y, v1])
                        elif t == 6: arte.append([x, y, w, h, a, v1, b])
                        p += 20 + ln
                    if ok:
                        o.write(json.dumps({"seq": seq, "screen": screen, "texts": texts, "icons": icons, "arte": arte}, ensure_ascii=False) + "\n"); n += 1
            time.sleep(0.002)
    return n


def frame_gaps(sess, out, seconds):
    """For `seconds`, when each new frame was published: the longest wait between two frames and every wait over
    100 ms (a pause the player sees), as JSON. Use `tap KEY` right before it to time what a button press does."""
    import json
    fr = sess / "frame"; last = None; prev = None; worst = 0.0; changes = 0; longs = []; all_g = []
    start = time.time(); end = start + seconds
    while time.time() < end:
        try:
            st = os.stat(fr); key = (st.st_ino, st.st_mtime_ns, st.st_size)
        except OSError:
            key = None
        now = time.time()
        if key is not None and key != last:
            if prev is not None:
                g = now - prev; worst = max(worst, g); all_g.append(g)
                if g > 0.1: longs.append([round(prev - start, 3), round(g, 3)])
            prev = now; last = key; changes += 1
        time.sleep(0.001)
    if prev is not None:
        g = time.time() - prev; worst = max(worst, g)
        if g > 0.1: longs.append([round(prev - start, 3), round(g, 3)])
    all_g.sort()
    pct = lambda q: round(all_g[min(len(all_g) - 1, int(q * len(all_g)))] * 1000, 1) if all_g else None
    res = {"seconds": seconds, "frames": changes, "worst_ms": round(worst * 1000, 1), "over_100ms": longs,
           "p50_ms": pct(0.50), "p95_ms": pct(0.95), "p99_ms": pct(0.99),
           "over_25ms": sum(1 for g in all_g if g > 0.025)}   # (over 1.5 frames at 60 Hz: a frame the player missed)
    Path(out).write_text(json.dumps(res) + "\n")
    return "%d quadros, maior espera %.1f ms, %d esperas > 100 ms" % (changes, worst * 1000, len(longs))


def frame_png(raw, out):
    from PIL import Image
    magic = raw[:4]
    if magic == b"TAF2":
        w, h = struct.unpack_from("<II", raw, 8); head = 32
    elif magic == b"TAF1":
        w, h = struct.unpack_from("<II", raw, 8); head = 16
    else:
        return None
    Image.frombytes("RGB", (w, h), raw[head:head + w * h * 3]).save(out)
    return (w, h)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--motor", required=True); ap.add_argument("--dados", required=True)
    ap.add_argument("--sram", required=True); ap.add_argument("--saida", required=True)
    ap.add_argument("--slot", type=int, default=0); ap.add_argument("--novo", action="store_true")
    ap.add_argument("--ui", action="store_true"); ap.add_argument("--env")
    ap.add_argument("--display", default=os.environ.get("DISPLAY", ":99"))
    ap.add_argument("script")
    a = ap.parse_args()
    out = Path(a.saida); out.mkdir(parents=True, exist_ok=True)
    sess = Path(tempfile.mkdtemp(prefix=".trs-session-", dir="/dev/shm")); os.chmod(sess, 0o700)
    env = {k: v for k, v in os.environ.items() if not k.startswith(("CT_", "TRS_"))}
    if a.env:
        for line in Path(a.env).read_text().splitlines():
            if "=" in line and not line.startswith("#"):
                k, v = line.split("=", 1)
                if k.startswith("CT_") and k not in ("CT_SRAM", "CT_DATA_DIR"): env[k] = v
                elif k in AJUSTES_TRS: env[k] = v              # the Abalone's own settings (not the session's)
    dados = Path(a.dados).resolve()
    sram_copia = out / "ct_sram.srm"                  # the motor writes saves: always a copy, never the player's file
    shutil.copy(a.sram, sram_copia)
    env.update({"DISPLAY": a.display, "TRS_EMBEDDED": "1", "TRS_SESSION_DIR": str(sess), "TRS_HOST_PID": str(os.getpid()),
                "TRS_HOST_FILTERS": "1", "TRS_FRAME_NATIVO": "1", "TRS_ABALONE_SESSION": "1",
                "CT_SRAM": str(sram_copia.resolve()), "CT_DATA_DIR": str(dados)})
    if a.ui: env["TRS_UI_ABALONE"] = "1"
    if a.novo:
        env["TRS_BOOT_PICK"] = "new"
    elif a.slot:
        sram = Path(a.sram).read_bytes()[:0x2000]
        env["TRS_BOOT_PICK"] = str(a.slot)
        env["TRS_BOOT_SLOT_SHA"] = hashlib.sha256(sram[(a.slot - 1) * 0xA00:a.slot * 0xA00]).hexdigest()
    log = open(out / "motor.log", "w")
    p = subprocess.Popen([a.motor, "--assets", str(dados / "ct_assets.dat"), "--boot"], env=env, stdout=log, stderr=subprocess.STDOUT)
    host = Host(sess); host.send(0); t0 = time.time()
    ver = Path(__file__).resolve().parent / "tui1_ver.py"
    try:
        for line in Path(a.script).read_text().splitlines():
            t = line.split()
            if not t or t[0].startswith("#"): continue
            if p.poll() is not None:
                print("motor saiu", p.returncode); break
            if t[0] == "wait": time.sleep(float(t[1]))
            elif t[0] == "press": host.press(t[1], float(t[2]) if len(t) > 2 else 0.12)
            elif t[0] == "hold": host.send(host.level | BITS[t[1]]); time.sleep(float(t[2])); host.send(host.level & ~BITS[t[1]]); time.sleep(0.2)
            elif t[0] == "shot":
                time.sleep(0.15)
                fr = sess / "frame"; ui = sess / "ui"
                raw = fr.read_bytes() if fr.exists() else b""
                size = frame_png(raw, out / (t[1] + ".png")) if raw else None
                if size: (out / (t[1] + ".taf")).write_bytes(raw)   # the frame as sent (for the Abalone's own drawing)
                if ui.exists(): shutil.copy(ui, out / (t[1] + ".tui"))
                if (sess / "rostos").exists(): shutil.copy(sess / "rostos", out / "rostos")   # the game's portraits
                if size and ui.exists():
                    subprocess.run([sys.executable, "-I", str(ver), str(out / (t[1] + ".png")), str(out / (t[1] + ".tui")),
                                    str(out / (t[1] + "-ui.png"))], check=False)
                print("shot", t[1], size, "ui" if ui.exists() else "sem ui")
            elif t[0] == "tap": host.send(host.level | BITS[t[1]]); time.sleep(0.05); host.send(host.level & ~BITS[t[1]])
            elif t[0] == "rec": print("rec", t[1], rec_ui(sess, out / (t[1] + ".rec"), float(t[2])), "sequencias")
            elif t[0] == "gaps": print("gaps", t[1], frame_gaps(sess, out / (t[1] + ".gaps"), float(t[2])))
            elif t[0] == "down": host.send(host.level | BITS[t[1]])
            elif t[0] == "up": host.send(host.level & ~BITS[t[1]])
            elif t[0] == "mem":
                rss = -1
                try:
                    for ln in Path("/proc/%d/status" % p.pid).read_text().splitlines():
                        if ln.startswith("VmRSS:"): rss = int(ln.split()[1])
                except OSError:
                    pass
                with open(out / (t[1] + ".mem"), "a") as fm: fm.write("%.1f %d\n" % (time.time() - t0, rss))
            elif t[0] == "quit": break
    finally:
        (sess / "quit").write_bytes(b"1")
        try: p.wait(timeout=5)
        except subprocess.TimeoutExpired:
            p.terminate()
            try: p.wait(timeout=5)
            except subprocess.TimeoutExpired: p.kill()
        shutil.rmtree(sess, ignore_errors=True)
        log.close()
    print("motor:", p.returncode)


if __name__ == "__main__":
    main()
