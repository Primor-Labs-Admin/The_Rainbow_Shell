# Compact battle target selection / Seleção de alvo compacta

Producer request: 2026-12-14. While WRAM $9609 is set, replace the compact action list with one small Abalone frame containing the confirmed action name. Attack uses the command label; techniques (single/double/triple) use resolved $9EE3; items use confirmed $9F35. Names use the selected game's text catalog by ID with the original name as fallback. No dependency on the VRAM list or its cursor. The target cursor remains independently drawn by field.c; party cards and the original contextual battle message (including enemy HP when available) remain. On cancellation, the game restores its list; after confirmation no target frame remains. No changes to gameplay, input, target eligibility, cost, or the classic layout.

Synthetic test updates cover target frame, exact names with stale VRAM, cancellation and confirmation, untranslated/translated labels and combo/item cases. Full build and Linux gameplay not yet verified.
