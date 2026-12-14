# Linux battle fixes and English interface / Correções Linux e interface inglesa

Base: The Rainbow Shell 1.0.8, main 0aa177e4d83bad3a0a8ed7ed5904beef5f65a9d1. Branch fix/linux-battle-i18n.

- Battle descriptions: resolve complete translated technique description before exposing the typed prefix; leave the real battle VWF cursor and fallback untouched.
- 2.5D: replace quadratic nearest-background search with a linear row pass, retaining the same left-side tie break. Includes exhaustive synthetic nearest-map checks. Real battle freezes still require reproduction and verification.
- English interface: initial catalog of 269 strings, separate launcher interface preference persisted in .choices.json and CT_IDIOMA=en passed to native screens. Some dynamic and secondary strings still require translation. Game text language remains independently selected.

Validation pending on this repository: full build, Godot headless test, Linux gameplay and release packaging. No game assets, ROMs or saves are added. No version bump or release before validation.

Additional compact targeting fix: see [COMPACT_TARGET_SELECTION.md](COMPACT_TARGET_SELECTION.md). Producer explicitly authorized integration into main on 2026-12-14 while retaining version 1.0.8. No new release, tag or executable is implied. Full validation remains pending; previous main commit is the rollback reference.
