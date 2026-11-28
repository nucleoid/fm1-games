# FM-1 Games

- This repository holds multiple games under `games/<name>/`.
- Keep each game's build and test instructions in its directory.
- Invaders currently includes its complete matching M-VAVE SDK/source kit.
  Its build scripts resolve paths relative to that game, not the collection root.
- Preserve SDK manifests, fixed flash limits, validation checks and license notices.
- Keep downloaded toolchains, build outputs, device logs and install receipts ignored.
- Run the affected game's tests and firmware checks for executable changes.
- Distinguish simulator tests, device build/hash verification and actual user gameplay.
- The next game is the vertical-scrolling rhythm game described in `games/rhythm/README.md`.
