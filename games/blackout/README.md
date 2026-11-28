# Blackout

Switch off all 27 piano-key lights. A press flips that key and its immediate neighbors in the same row. An upper key also flips the two lower keys beneath it. The LCD mirrors the physical lights. Both lit and dark keys are playable.

Press **PLAY**, then press the far-left lower key to clear circuit 1. Press **SEQ** to advance. Circuit 2 shows how the far-left upper key affects both rows. A mint marker on the LCD points out the suggested move on these two circuits.

There are 20 circuits. Par gives the fewest presses needed to clear each one. Your best move count per circuit lasts until power-off.

| Control | Action |
| --- | --- |
| FX / SEQ in the menu | Choose the previous / next circuit |
| PLAY | Start the selected circuit or restart after a move |
| All 27 piano keys | Toggle lights |
| REC | Undo a move, including the winning move. The latest 128 presses can be undone. |
| SEQ after a clear | Start the next circuit. Circuit 20 wraps to 1. |
| HOME during play | Return to circuit selection |
| MASTER | Adjust move, undo and clear sounds |

Available panel actions light up. Piano LEDs show the actual puzzle, including on the selection screen.

## Build and test

Run inside `games/blackout` on Windows. Use the matching JieLi 2.5.3 toolchain for firmware. The web build uses WASI SDK 27 and supports an existing installation via `FM1_WASI_SDK`.

```powershell
./sdk/Build.ps1 -FirmwareOnly -Toolchain 'C:/JL/pi32'
./tools/Build-Web.ps1 -LocalPreview
node tests/blackout_simulator_test.cjs
```

Open `build/preview/index.html` for the SDK simulator. The test drives its C firmware through the virtual panel, solves all circuits from the LEDs, checks their minimum move counts and compares the LCD with every key light.

## USB installation

Plug in and power on the FM-1, then ask your coding agent to install Blackout. Installing replaces the currently loaded game. The Windows transport requires Node.js and Python. After building and testing the firmware, use the vendor updater through the included adapter. For an authorized install without a backup:

```powershell
node tools/device-maintenance.cjs inspect
node tools/device-maintenance.cjs install-authorized-no-backup
node tools/device-maintenance.cjs inspect
```

The final inspection must return `same: true` for the built image. The installer checks the validated package SHA-256. The original kit documentation and terms are in [UPSTREAM_README.md](UPSTREAM_README.md), [LICENSE.md](LICENSE.md) and [THIRD_PARTY.md](THIRD_PARTY.md).
