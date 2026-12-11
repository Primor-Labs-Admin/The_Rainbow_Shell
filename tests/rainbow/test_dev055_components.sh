#!/bin/sh
# Linux, existing Unix Makefiles build of TheRainbowShell; no commercial inputs.
set -eu
build=$(realpath "$1")
source=$(realpath "$2")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT HUP INT TERM
cd "$build"
objcopy --redefine-sym main=ct_motor_test_main CMakeFiles/TheRainbowShell.dir/src/field.c.o "$work/field.o"
"${CC:-cc}" -O2 -std=gnu11 -I"$source/src" -I"$source/snes" -c "$source/tests/ct_te_state_components_test.c" -o "$work/test.o"
python3 - "$work" <<'PY'
import shlex,subprocess,sys
from pathlib import Path
w=Path(sys.argv[1]); args=shlex.split(Path('CMakeFiles/TheRainbowShell.dir/link.txt').read_text()); args=[str(w/'field.o') if a=='CMakeFiles/TheRainbowShell.dir/src/field.c.o' else a for a in args];args.insert(1,str(w/'test.o'));args[args.index('-o')+1]=str(w/'test');subprocess.run(args,check=True)
PY
"$work/test"
