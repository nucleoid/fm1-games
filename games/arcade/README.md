# FM1 Arcade

Invaders, Pulsefall and Blackout together in one firmware, with a startup game chooser.

- Turn **SELECT** to choose a game, then press **PLAY** to open it.
- **Hold HOME for three quarters of a second** to return to the chooser.
- A short HOME press keeps the current game's usual action.
- Switching pauses Invaders and Pulsefall. Open either game again and press PLAY to resume.
- Blackout keeps its current circuit, moves and undo history.
- Scores, track selection and progress last until power-off.
- Panel buttons light when usable. The chooser is silent.
- A four-bar battery gauge stays at the top right on every screen and updates while idle.

The games keep their existing controls. Invaders uses the far-left and far-right keys to move and the keys immediately beside them to fire. Pulsefall uses the two bottom-row keys at each end. Blackout uses all 27 piano keys. MASTER controls volume.

This directory contains the complete matching SDK kit and the integrated game sources. The individual versions in sibling directories remain separately buildable. Changes to a standalone game's code need to be carried into this integrated version as well.

## Build and test

Run inside `games/arcade`. Use JieLi 2.5.3 for firmware and WASI SDK 27 for the simulator.

```powershell
./sdk/Build.ps1 -FirmwareOnly -Toolchain 'C:/JL/pi32'
./tools/Build-Web.ps1 -LocalPreview
node tests/arcade_simulator_test.cjs
node tests/invaders_simulator_test.cjs
node tests/rhythm_simulator_test.cjs
node tests/blackout_simulator_test.cjs
```

Set `FM1_WASI_SDK` to reuse an existing WASI SDK directory. Open `build/preview/index.html` for the SDK's complete virtual FM-1 panel.

The tests cover repeated switching, held-key isolation, silence on the chooser, inactive game clocks, preserved state, all eight full rhythm charts, all 20 puzzle solutions, Invaders movement/fire and volume, and unchanged simulated flash.

## Install

Plug the FM-1 into USB, turn it on, and ask your coding agent to install FM1 Arcade. This image includes all three games.

After building and checking the image, the Windows adapter uses the unchanged vendor updater and verifies the installed build after reboot. It requires Node.js and Python.

```powershell
node tools/device-maintenance.cjs inspect
node tools/device-maintenance.cjs install-authorized-no-backup
node tools/device-maintenance.cjs inspect
```

The installer pins the validated firmware package SHA-256. A changed build needs its validation and pin refreshed. The final inspection must report `same: true`.

Original SDK documentation and terms are retained in [UPSTREAM_README.md](UPSTREAM_README.md), [LICENSE.md](LICENSE.md) and [THIRD_PARTY.md](THIRD_PARTY.md).
