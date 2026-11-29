# FM-1 Games

- This repository holds multiple games under `games/<name>/`.
- Keep each game's build and test instructions in its directory.
- Invaders currently includes its complete matching M-VAVE SDK/source kit.
  Its build scripts resolve paths relative to that game, not the collection root.
- Preserve SDK manifests, fixed flash limits, validation checks and license notices.
- Keep downloaded toolchains, build outputs, device logs and install receipts ignored.
- Run the affected game's tests and firmware checks for executable changes.
- Distinguish simulator tests, device build/hash verification and actual user gameplay.
- Pulsefall, the vertical-scrolling rhythm game, lives in `games/rhythm/` and also includes its complete matching SDK kit.
- Pulsefall timing is driven by audio sample count. Keep chart judgement and song scheduling on the same rational sample grid; never substitute display or wall-clock time.

- FM1 Arcade in `games/arcade/` combines all three games with a chooser. Preserve short HOME actions, hold HOME to choose games, and retain game state across switches. Its integrated sources are independent copies and need matching fixes when changing a standalone game.
- Always show the battery gauge at the top right of every game screen and the chooser. Preserve it on menus, pause and results, and update it on idle screens. Regenerate all README screenshots after display changes.
