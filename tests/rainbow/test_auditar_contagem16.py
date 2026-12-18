#!/usr/bin/env python3
"""tools/te_auditar_pacote.py: a 16-bit counting run (a compiler's loop constant) is a false positive, nothing else is."""
import importlib.util, os, random
from pathlib import Path

TOOL = Path(__file__).resolve().parents[2] / "tools" / "te_auditar_pacote.py"
spec = importlib.util.spec_from_file_location("te_auditar_pacote", TOOL)
a = importlib.util.module_from_spec(spec); spec.loader.exec_module(a)
c = bytes(x for i in range(32) for x in (i, 0))          # 00 00 01 00 02 00 ... 1f 00 (64 B, found in the motor)
checks = 0
assert a.contagem16(c); checks += 1
assert a.contagem16(c[1:]) and a.contagem16(c[:-1]) and a.contagem16(c[3:41]); checks += 1     # any start/end byte
assert a.contagem16(bytes(x for i in range(0x1F0, 0x210) for x in (i & 255, i >> 8))); checks += 1   # carries 0x1FF->0x200
# Negative: one changed byte, an 8-bit count, inconsistent edges, too short, random bytes.
bad = bytearray(c); bad[20] = 9
assert not a.contagem16(bytes(bad)); checks += 1
assert not a.contagem16(bytes(range(40))); checks += 1
assert not a.contagem16(bytes([7]) + c[1:]) and not a.contagem16(c + bytes([9])); checks += 1
assert not a.contagem16(c[:14]); checks += 1
rnd = random.Random(7)
assert not any(a.contagem16(bytes(rnd.randrange(256) for _ in range(64))) for _ in range(200)); checks += 1
print("auditoria contagem 16 bits: %d verificações" % checks)
