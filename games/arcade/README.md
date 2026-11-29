# FM1 Arcade

Eight games in one firmware, with a scrolling startup game chooser: Invaders,
Pulsefall, Blackout, Ricochet, Echo Chamber, Coil, Stackfall and Afterburn.

- Turn **SELECT** to choose a game, then press **PLAY** to open it.
- **Hold HOME for three quarters of a second** to return to the chooser.
- A short HOME press keeps the current game's usual action.
- Switching pauses action games and Echo Chamber. Open a paused game and press PLAY to resume.
- Blackout keeps its current circuit, moves and undo history.
- Scores, track selection and progress last until power-off.
- Panel buttons light when usable. The chooser is silent.
- A four-bar battery gauge stays at the top right on every screen and updates while idle.

The games keep their existing controls. Invaders uses the far-left and far-right keys to move and the keys immediately beside them to fire. Pulsefall uses the two bottom-row keys at each end. Blackout uses all 27 piano keys. MASTER controls volume.

## New games

All five new games use **PLAY** to start, pause, resume or retry, **REC** to
restart during a game, and short **HOME** to return to that game's menu.
Hold HOME to return to the chooser. Best scores and paused progress last until
power-off. MASTER adjusts all sound, including Coil's loop and Afterburn's engine.

The **outer four white keys** are the two bottom-row keys at each end, ordered
left to right. The **centre key** is the lower white key just right of centre
(physical piano key ID 14).

| Game | Controls and rules |
| --- | --- |
| Ricochet | Turn **KNOB4** slowly for fine paddle adjustments or quickly for accelerated sweeps. Reversing restores fine control; stopping the knob stops the paddle. SELECT has no gameplay action. Tap any outer control key to launch. Clear each wave with three starting lives. Orange bricks explode through their neighbours; cyan bricks grant multiball and one stored extra life, redeemed with the centre key. |
| Echo Chamber | Watch and listen, then repeat the sequence using the outer four white keys. Each correct round adds one note, up to 32. A wrong key ends the game. Input is ignored during the demonstration. |
| Coil | Outer four white keys: **left, up, down, right**. Eat orange food, avoid walls, grey obstacles and your own body. Reversals are rejected. Each food adds a note to a synthesized loop, up to eight notes; speed rises with score. Key lights point toward food. |
| Stackfall | Left pair: **move left/right**; right pair: **rotate clockwise/counterclockwise**. Centre white key: **hard drop**. Hold movement keys to repeat. Complete rows to clear them; multiple simultaneous rows earn larger bonuses. Gravity speeds up with cleared lines. Next piece appears at right. |
| Afterburn | Outermost white keys steer left/right; either immediately inward white key boosts. Avoid orange cars and collect green **F** fuel cans. Boost consumes fuel faster and doubles distance points; close overtakes earn a bonus. Crash or empty fuel ends the run. |

Screenshots are in the [collection guide](../../README.md#screenshots).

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
./tools/Test-Extras.ps1
```

Set `FM1_WASI_SDK` to reuse an existing WASI SDK directory. Open `build/preview/index.html` for the SDK's complete virtual FM-1 panel.

The tests cover all eight games, repeated switching, held-key isolation, silence
on the chooser, inactive clocks, preserved state, all eight full rhythm charts,
all 20 puzzle solutions, new-game rules and 100,000 stress steps, KNOB4 isolation,
audio/mute and unchanged simulated flash. From the collection root, run
`node tests/battery_simulator_test.cjs` after building all four simulators to
check battery updates on menus, gameplay, pauses and results.
`./tools/Test-Encoders.ps1 -WasiSdk <sdk-directory>` from the collection root
checks the shared hardware decoder against fast/slow turns, reversals, contact
bounce and invalid transitions. It verifies that all four decoder copies match.

## Install

Plug the FM-1 into USB, turn it on, and ask your coding agent to install FM1 Arcade. This image includes all eight games.

After building and checking the image, the Windows adapter uses the unchanged vendor updater and verifies the installed build after reboot. It requires Node.js and Python.

```powershell
node tools/device-maintenance.cjs inspect
node tools/device-maintenance.cjs install-authorized-no-backup
node tools/device-maintenance.cjs inspect
```

The installer pins the validated firmware package SHA-256. A changed build needs its validation and pin refreshed. The final inspection must report `same: true`.

Original SDK documentation and terms are retained in [UPSTREAM_README.md](UPSTREAM_README.md), [LICENSE.md](LICENSE.md) and [THIRD_PARTY.md](THIRD_PARTY.md).

The firmware keeps the fixed SDK's required radio and audio entry points while
discarding the unreachable synth UI. Flash layout, SDK manifests and minimum
runtime heap checks remain unchanged. Simulator checks and firmware/hash
verification do not replace physical gameplay and listening on the device.

The eight-game build, including Ricochet's accelerated KNOB4 controls and the
fast-turn encoder fix, was installed on the connected FM-1 on 2026-11-29.
The updater verified the reboot, and a separate USB reconnect returned
`same: true` for build
`938158dc11addb4864fdea632d3b7c2a58b34642d4cc54fae0143894a2763a42`.
Its app image is 426,396 bytes with 240,908 bytes of runtime heap; the packaged
image fits the unchanged flash layout. Installation evidence stays ignored in
`build/device/ricochet-encoder-install.log`, `install-receipt.json` and `identity.json`.
Physical gameplay and listening have not been verified by the coding agent.
