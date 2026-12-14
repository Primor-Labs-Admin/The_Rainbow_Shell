#!/usr/bin/env bash
# No game data: verify the launcher and the music preference in an isolated copy.
set -euo pipefail
cd "$(dirname "$0")/.."
GODOT=${GODOT:?set GODOT to the Godot 4.4.1 editor or release runtime}
GODOT="$(realpath "$GODOT")"
T="$(mktemp -d /tmp/trs-menu-XXXXXX)"
trap 'rm -rf -- "$T"' EXIT
mkdir -p "$T/abalone" "$T/xdg" "$T/dados"
cp -a abalone/project "$T/abalone/project"
export XDG_DATA_HOME="$T/xdg" TRS_DADOS="$T/dados"
P="$T/abalone/project"
# Import is required for a fresh checkout; release runtime can use the pre-imported project.
if [[ ! -d "$P/.godot/imported" ]]; then
    timeout 180 "$GODOT" --headless --path "$P" --import
fi
for test in test_menu_music test_interface_language test_game_mode; do
    timeout 60 "$GODOT" --headless --path "$P" --script "res://$test.gd"
done
xvfb-run -a timeout 90 "$GODOT" --path "$P" --audio-driver Dummy --script res://test_menu_music_launcher.gd
