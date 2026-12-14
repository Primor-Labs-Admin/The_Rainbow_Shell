# Maintenance 1.0.8 — persistent game mode

Settings > Game mode: Original / Rainbow Shell. Original selects the existing classic launch path for every new game, resume, slot and recovery; hides mod controls, keeps the installed packages and Rainbow preferences; disables classic automatic/quick checkpoints. Launcher display, language, accessibility and controls remain available. Save format and existing slots are unchanged. Existing users default to Rainbow Shell unless they explicitly select Original.

Regression: `godot --headless --path abalone/project -s test_game_mode.gd`. Also validate restart/persistence, launch environment with all mods installed, new game, save resume, recovery, both languages, both platform packages. No version or tag change. Source review performed; full runtime/build and packaging verification pending. Do not claim release assets updated until rebuilt and checked.
