#!/bin/sh
set -eu
src=$(cd "$1" && pwd)
# The joint fixture is included in ct_te_audio_component_test.c (actual target objects).
sh "$src/tests/test_dev0518.sh" "$@"
