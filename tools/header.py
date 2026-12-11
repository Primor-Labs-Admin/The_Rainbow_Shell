import sys, hashlib, zlib, struct

path = sys.argv[1]
rom = open(path, 'rb').read()
print("size:", len(rom), "bytes (%d Mbit)" % (len(rom) * 8 // (1024 * 1024)))
print("crc32: %08X" % (zlib.crc32(rom) & 0xffffffff))
print("md5:  ", hashlib.md5(rom).hexdigest())
print("sha1: ", hashlib.sha1(rom).hexdigest())

def score(base):
    h = rom[base:base + 0x30]
    chk, = struct.unpack_from('<H', h, 0x1E)
    comp, = struct.unpack_from('<H', h, 0x1C)
    return (chk ^ comp) == 0xFFFF, h

for name, base in (("LoROM", 0x7FC0), ("HiROM", 0xFFC0)):
    ok, h = score(base)
    print("\n[%s header @ %06X] checksum/complement valid: %s" % (name, base, ok))
    if ok:
        title = h[0:21].decode('ascii', 'replace')
        mapmode, carttype, romsz, ramsz, region, dev, ver = h[21], h[22], h[23], h[24], h[25], h[26], h[27]
        comp, chk = struct.unpack_from('<HH', h, 0x1C)
        print("  title:     %r" % title)
        print("  map mode:  %02X (%s, %s)" % (mapmode, "HiROM" if mapmode & 1 else "LoROM", "FastROM 3.58MHz" if mapmode & 0x10 else "SlowROM"))
        chips = {0x00: "ROM only", 0x01: "ROM+RAM", 0x02: "ROM+RAM+battery"}
        print("  cart type: %02X (%s)" % (carttype, chips.get(carttype, "coprocessor present!")))
        print("  ROM size:  %d KB" % (1 << romsz))
        print("  SRAM size: %d KB" % ((1 << ramsz) if ramsz else 0))
        print("  region:    %02X  developer: %02X  version: 1.%d" % (region, dev, ver))
        # compute real checksum
        s = sum(rom) & 0xFFFF
        print("  stored checksum %04X, computed %04X -> %s" % (chk, s, "OK" if s == chk else "MISMATCH"))
        vec = rom[base + 0x20: base + 0x40]
        names_n = ["-", "-", "COP", "BRK", "ABORT", "NMI", "-", "IRQ"]
        names_e = ["-", "-", "COP", "-", "ABORT", "NMI", "RESET", "IRQ/BRK"]
        nat = struct.unpack('<8H', vec[:16]); emu = struct.unpack('<8H', vec[16:])
        print("  native vectors:   ", {n: "%04X" % v for n, v in zip(names_n, nat) if n != "-"})
        print("  emulation vectors:", {n: "%04X" % v for n, v in zip(names_e, emu) if n != "-"})
