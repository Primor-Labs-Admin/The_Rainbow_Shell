#!/usr/bin/env python3
"""Exercise the real CTWD reader with synthetic bytes; no game data needed."""
import os
import pathlib
import struct
import subprocess
import tempfile

MOTOR = pathlib.Path(__file__).resolve().parents[1]
HARNESS = r'''
#include "widext.h"
#include <stdlib.h>
#include <string.h>
int main(int argc, char **argv) {
  if (argc != 2) return 1;
  int mode = atoi(argv[1]), w = -1, h = -1;
  CtWideExt e;
  memset(&e, 0, sizeof e);
  if (CtWideExtAvailable() != (mode != 0)) return 2;
  if (CtWideExtGet(7, &e) != (mode == 1 || mode == 2)) return 3;
  const uint8_t *im = CtWideExtImage("synthetic.png", &w, &h);
  if (mode == 0 || mode == 1) {
    if (im || w != -1 || h != -1) return 4;
  } else if (!im || w != 1 || h != 1 || im[0] != 17 || im[3] != 255) return 5;
  if (mode == 1 || mode == 2) {
    if (e.w != 1 || e.h != 1 || e.planes[0] != 1 || e.planes[4] != 0) return 6;
  }
  if (mode == 2) {
    if (!e.slotChips[0] || e.slotChips[0][0] != 3 || !e.pageSheet[2] ||
        e.pageSheet[2][0] != 5 || e.nMeta != 1 || e.metaIds[0] != 0 ||
        e.metaCorners[0] != 1 || !e.steamPal || e.steamPal[0] != 9) return 7;
  }
  if (mode == 1 && (e.nMeta || e.slotChips[0] || e.pageSheet[2] || e.steamPal)) return 8;
  if (CtWideExtGet(-1, &e) || CtWideExtGet(512, &e) ||
      CtWideExtGet(7, NULL) || CtWideExtGet(8, &e) ||
      CtWideExtImage("missing", &w, &h) || CtWideExtImage(NULL, &w, &h) ||
      CtWideExtImage("synthetic.png", NULL, &h)) return 9;
  if (CtWideExtAvailable() != (mode != 0)) return 10;
  if (getenv("CT_TEST_REPORT")) {
    CtWideExtReportUse(-1); CtWideExtReportUse(3);
    CtWideExtReportUse(0); CtWideExtReportUse(0);
    CtWideExtReportUse(1); CtWideExtReportUse(2);
  }
  return 0;
}
'''

def header(nloc=1, nset=0, nsheet=0, version=3):
    return b"CTWD" + struct.pack("<IIII", version, nloc, nset, nsheet)

def loc(index=7, w=1, h=1, value=1, slots=b"\xff"*6, metas=(), pages=()):
    cells = [value] + [0]*(5*w*h-1) if w*h else []
    return (struct.pack("<HBB", index,w,h)
            + struct.pack("<"+"H"*len(cells), *cells)
            + slots + struct.pack("<H",len(metas)) + b"".join(metas)
            + bytes([len(pages)]) + b"".join(struct.pack("<BH",*p) for p in pages))

def meta(index=0, chip=1, palette=0, flags=0):
    return struct.pack("<H",index) + struct.pack("<HBB",chip,palette,flags)*4

def image(name=b"synthetic.png", w=1, h=1):
    return bytes([len(name)])+name+struct.pack("<HH",w,h)+bytes([17,34,51,255])

def spcl(*images):
    return b"SPCL"+struct.pack("<I",len(images))+b"".join(images)

def pals(*indices):
    return b"PALS"+struct.pack("<I",len(indices))+b"".join(
        struct.pack("<H",i)+bytes([9])+bytes(255) for i in indices)

def main():
    basic = header()+loc()
    chip = bytes([4])+bytes([3])*8192
    sheet = bytes([5])*65536
    rich = header(nset=1,nsheet=1)+chip+sheet+loc(
        slots=bytes([4])+b"\xff"*5,metas=(meta(),),pages=((2,0),))+spcl(image())+pals(7)
    cases = [
        ("basic",basic,1), ("rich",rich,2), ("image-only",header(0)+spcl(image()),3),
        ("empty-resource",header(0),0), ("wrong-version",header(version=2)+loc(),0),
        ("bad-magic",b"BAD!"+basic[4:],0), ("unknown-tail",basic+b"junk",0),
        ("truncated-second-location",header(2)+loc()+loc(index=9)[:-1],0),
        ("duplicate-location",header(2)+loc()+loc(),0),
        ("out-of-range-location",header()+loc(index=512),0),
        ("zero-width",header()+loc(w=0),0), ("zero-height",header()+loc(h=0),0),
        ("unsupported-cell",header()+loc(value=2049),0),
        ("missing-chip-set",header()+loc(slots=bytes([4])+b"\xff"*5),0),
        ("duplicate-chip-set",header(nset=2)+chip+chip+loc(),0),
        ("invalid-chip-pixel",header(nset=1)+bytes([4,16])+bytes(8191)+loc(),0),
        ("truncated-chip-set",header(nset=1)+chip[:-1],0),
        ("truncated-sheet",header(nsheet=1)+sheet[:-1],0),
        ("too-many-locations",header(513),0), ("too-many-sets",header(nset=256),0),
        ("huge-sheet-count",header(nsheet=0xffffffff),0),
        ("duplicate-meta",header()+loc(metas=(meta(),meta())),0),
        ("bad-meta-id",header()+loc(metas=(meta(index=512),)),0),
        ("bad-meta-chip",header()+loc(metas=(meta(chip=1024),)),0),
        ("bad-meta-palette",header()+loc(metas=(meta(palette=16),)),0),
        ("bad-meta-flags",header()+loc(metas=(meta(flags=8),)),0),
        ("invalid-page-index",header(nsheet=1)+sheet+loc(pages=((8,0),)),0),
        ("missing-sheet",header()+loc(pages=((2,0),)),0),
        ("duplicate-page",header(nsheet=1)+sheet+loc(pages=((2,0),(2,0))),0),
        ("duplicate-image",basic+spcl(image(),image()),0),
        ("invalid-image-name",basic+spcl(image(b"../x")),0),
        ("zero-image-size",basic+spcl(image(w=0)),0),
        ("large-image-size",basic+spcl(image(w=65535,h=65535)),0),
        ("truncated-image",basic+spcl(image())[:-1],0),
        ("duplicate-palette",header(2)+loc()+loc(index=9)+pals(7,7),0),
        ("missing-palette-location",basic+pals(9),0),
        ("truncated-palette-after-valid-image",basic+spcl(image())+pals(7)[:-1],0),
        ("trailing-section",rich+b"PALS"+bytes(4),0),
    ]
    # Every strict prefix of the legacy base is invalid, including a short header.
    cases += [(f"base-prefix-{i}",basic[:i],0) for i in range(len(basic))]
    with tempfile.TemporaryDirectory(prefix="ctwd-test-") as t:
        root = pathlib.Path(t)
        (root/"harness.c").write_text(HARNESS)
        exe = root/"ctwd-test"
        subprocess.run(["cc","-std=c11","-Wall","-Wextra","-Werror",
                        "-I",str(MOTOR/"src"),str(root/"harness.c"),
                        str(MOTOR/"src/widext.c"),"-o",str(exe)],check=True)
        fixture = root/"ct_wide.dat"
        env = dict(os.environ)
        fixture.write_bytes(basic)
        env.pop("CT_WIDE_DAT",None)
        subprocess.run([str(exe),"0"],env=env,cwd=root,check=True)
        env["CT_WIDE_DAT"] = str(root/"absent.ctwd")
        subprocess.run([str(exe),"0"],env=env,cwd=root,check=True)
        env["CT_WIDE_DAT"] = str(fixture)
        for name, data, mode in cases:
            fixture.write_bytes(data)
            run = subprocess.run([str(exe),str(mode)],env=env,cwd=root)
            if run.returncode:
                raise RuntimeError(f"{name}: {run.returncode}")
        # Enforce size limit before reading a huge sparse fixture.
        with fixture.open("wb") as f:
            f.truncate(128*1024*1024+1)
        subprocess.run([str(exe),"0"],env=env,cwd=root,check=True)
        report = root/"report.txt"
        env["CT_WIDE_REPORT"] = str(report)
        env.pop("CT_WIDE_MOD",None)
        env["CT_TEST_REPORT"] = "1"
        fixture.write_bytes(basic)
        subprocess.run([str(exe),"1"],env=env,cwd=root,check=True)
        assert not report.exists(), "without selection"
        env["CT_WIDE_MOD"] = "test=on"
        fixture.write_bytes(b"invalid")
        subprocess.run([str(exe),"0"],env=env,cwd=root,check=True)
        assert not report.exists(), "invalid data"
        fixture.write_bytes(basic)
        env.pop("CT_TEST_REPORT")
        subprocess.run([str(exe),"1"],env=env,cwd=root,check=True)
        assert not report.exists(), "parse alone"
        env["CT_TEST_REPORT"] = "1"
        subprocess.run([str(exe),"1"],env=env,cwd=root,check=True)
        assert report.read_text() == "CTWD/3 composed field\nCTWD/3 composed battle\nCTWD/3 composed special\n"
    print(f"CTWD: {len(cases)+7} controles positivos/negativos OK")

if __name__ == "__main__":
    main()
