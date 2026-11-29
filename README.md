# FM-1 Games

Games for the M-VAVE FM-1's own screen, backlit keys and audio output.
**FM1 Arcade** puts eight games together on the device,
with a startup game chooser.

## Install FM1 Arcade

Plug your FM-1 into your computer via USB, turn it on, and ask your coding
agent to install **FM1 Arcade** from this repository. One installation includes
all eight games and Pulsefall's four tracks.

For example:

> Install FM1 Arcade from https://github.com/nucleoid/fm1-games on my connected FM-1.

After installation, the device boots into the game chooser. Turn **SELECT**
to choose a game, then press **PLAY** to open it.

The [FM1 Arcade guide](games/arcade/README.md) covers building, testing and
USB installation with the included Windows tools.

## Choose and switch games

| Control | Action |
| --- | --- |
| SELECT in the chooser | Scroll through eight games, wrapping at either end |
| PLAY in the chooser | Open the selected game |
| Hold HOME in any game | Return to the chooser after about three quarters of a second |
| Short HOME press | Perform the current game's HOME action |
| MASTER | Adjust volume |

Switching pauses action games and Echo Chamber. Reopen a paused game and press
**PLAY** to resume. Blackout keeps its current circuit, moves and undo history.
Progress and best scores stay in memory until power-off.

The battery gauge stays visible at the top right on the chooser and every game
screen, including menus, paused games and results. Its four bars approximate
charge from the FM-1 battery ADC reading.

Available panel actions light up. In Invaders and Pulsefall, the piano lights
identify the controls. In Blackout, they show the puzzle itself.

## Included games

| Game | Play |
| --- | --- |
| [Invaders](games/invaders/INVADERS.md) | Space Invaders style shooter with waves, shields, bombs, music and effects |
| [Pulsefall](games/rhythm/README.md) | Four-lane rhythm game with four original tracks, Normal/Hard charts, combos and accuracy scoring |
| [Blackout](games/blackout/README.md) | Lights Out across all 27 piano keys, with 20 circuits and undo |
| [Ricochet](games/arcade/README.md#new-games) | KNOB4-controlled brick breaker with explosive bricks, multiball and waves |
| [Echo Chamber](games/arcade/README.md#new-games) | Repeat growing sequences of illuminated keys and synth tones |
| [Coil](games/arcade/README.md#new-games) | Snake with obstacles, food and a growing musical loop |
| [Stackfall](games/arcade/README.md#new-games) | Seven falling block shapes, rotation, line clears and increasing speed |
| [Afterburn](games/arcade/README.md#new-games) | Dodge traffic, collect fuel and boost for extra points |

Ricochet uses **KNOB4**: turn slowly for fine paddle adjustments and quickly
for accelerated sweeps. Reversing restores fine control; the paddle stops when
you stop turning.

The original three game guides also document their separately buildable versions.
The five new games live in the combined firmware in [games/arcade](games/arcade/README.md).

## Screenshots

<img src="docs/screenshots/arcade-chooser.png" alt="FM1 Arcade scrolling chooser, first three games" width="320">
<img src="docs/screenshots/arcade-more-games.png" alt="FM1 Arcade chooser showing Coil, Stackfall and Afterburn" width="320">

Actual game screens captured from the included SDK simulators, enlarged 2×.

| Invaders | Pulsefall | Blackout |
| --- | --- | --- |
| <img src="docs/screenshots/invaders-gameplay.png" alt="Invaders gameplay with alien formations, shields and laser shots" width="320"> | <img src="docs/screenshots/pulsefall-gameplay.png" alt="Pulsefall gameplay with four coloured note lanes and a combo counter" width="320"> | <img src="docs/screenshots/blackout-gameplay.png" alt="Blackout circuit 12 with the lit keys and move count" width="320"> |
| <img src="docs/screenshots/invaders-menu.png" alt="FM1 Invaders title screen and controls" width="320"> | <img src="docs/screenshots/pulsefall-menu.png" alt="Pulsefall track selection menu and controls" width="320"> | <img src="docs/screenshots/blackout-menu.png" alt="Blackout tutorial circuit and rules" width="320"> |

[Regenerate these screenshots](docs/screenshots/README.md).

| Ricochet | Echo Chamber | Coil |
| --- | --- | --- |
| <img src="docs/screenshots/ricochet-gameplay.png" alt="Ricochet brick breaker" width="240"> | <img src="docs/screenshots/echo-chamber-gameplay.png" alt="Echo Chamber memory sequence" width="240"> | <img src="docs/screenshots/coil-gameplay.png" alt="Coil snake and obstacles" width="240"> |

| Stackfall | Afterburn |
| --- | --- |
| <img src="docs/screenshots/stackfall-gameplay.png" alt="Stackfall falling blocks" width="240"> | <img src="docs/screenshots/afterburn-gameplay.png" alt="Afterburn traffic and fuel" width="240"> |

## Invaders

Move with the **far-left key** and **far-right key**. Hold either key
immediately inward from those movement keys to fire.

| Control | Action |
| --- | --- |
| PLAY or short HOME press | Start, pause/resume, or restart after game over |
| REC during play | Use one bomb per wave |
| MASTER | Volume |

Survive increasingly fast alien formations with three lives and destructible
shields. Bombs clear enemy shots and the lowest enemy row. Original looping
music and effects accompany the action.

## Pulsefall

Use the **two bottom-row white keys at each end** of the keyboard. The left
pair controls lanes 1?2 and the right pair lanes 3?4, reading left to right.
Their LEDs stay lit.

Each track has a four-beat count-in, 32 bars of music, and Normal and Hard charts.

| Track | Tempo | Style |
| --- | --- | --- |
| Neon Current | 128 BPM | Electro pulse |
| Midnight Circuit | 112 BPM | Laid-back, syncopated groove |
| Glass Runner | 144 BPM | Bright arpeggios |
| Solar Drive | 160 BPM | Fast arcade energy |

| Control | Action |
| --- | --- |
| PLAY | Start, pause/resume, or retry from results |
| REC | Restart the current track |
| Short HOME press | Return to track selection |
| FX / SEQ on the track menu | Previous / next track |
| SEQ on results | Start the next track |
| OCT ? / + on the track menu | Switch Normal / Hard |
| K1 on the track menu or while paused | Adjust timing offset |
| MASTER | Volume |

On results, **PLAY retries** the same track and **SEQ starts the next track**.
After Solar Drive, next wraps back to Neon Current. Best scores are kept
separately for each track and difficulty.

## Blackout

Turn every piano-key light off. Pressing a key flips itself and its immediate
neighbors on the same row. An upper key also flips the two lower keys beneath
it. All 27 keys are playable, including dark keys, and the screen mirrors
their lights.

| Control | Action |
| --- | --- |
| FX / SEQ on the circuit menu | Previous / next circuit |
| PLAY | Start the selected circuit, or restart after a move |
| REC | Undo a move, including the winning move |
| SEQ after clearing a circuit | Start the next circuit, wrapping after circuit 20 |
| Short HOME press | Return to circuit selection |
| MASTER | Volume for move, undo and clear sounds |

To solve the first circuit, press **PLAY**, then tap the **far-left lower key**.
The first two circuits introduce lower- and upper-key moves. Par shows the
fewest presses needed to solve each circuit. The latest 128 presses can be undone.

## Build and develop

Use Windows PowerShell, the matching JieLi 2.5.3 toolchain for firmware,
and WASI SDK 27 for the simulator. Build the combined firmware from
`games/arcade`:

```powershell
cd games/arcade
./sdk/Build.ps1 -FirmwareOnly -Toolchain 'C:/JL/pi32'
./tools/Build-Web.ps1 -LocalPreview
node tests/arcade_simulator_test.cjs
node tests/invaders_simulator_test.cjs
node tests/rhythm_simulator_test.cjs
node tests/blackout_simulator_test.cjs
```

After building all four web simulators, run `node tests/battery_simulator_test.cjs`
from the repository root to check battery visibility and live charge changes
in the combined and standalone firmware.

Set `FM1_WASI_SDK` to reuse an existing WASI SDK directory. After the web build,
open `build/preview/index.html` for the complete virtual FM-1 panel.
The [Arcade guide](games/arcade/README.md) includes the USB installation commands.

Each firmware directory includes its matching M-VAVE source and binary SDK
kit. Standalone builds live in `games/invaders/`, `games/rhythm/` and
`games/blackout/`. Arcade has its own integrated copies of the game sources,
so fixes to a standalone game also need to be carried into `games/arcade/`.

New games get their own directory and need integration into Arcade's chooser,
controls and audio dispatch to join the combined firmware. Run the affected
game tests and the Arcade switching tests, and verify the combined flash and
SRAM limits before installing.

Build outputs, downloaded compilers, device logs and local installation
receipts stay out of Git. Building and testing produce local artifacts.
USB installation is a separate step.

## Upstream and licensing

The firmware kits are based on [m-vave/fm1_open](https://github.com/m-vave/fm1_open),
commit `4c7496daac04a95ff10d1afdcc8f9ead2dbabc41`. Original source,
SDK manifests, copyright notices, licenses and third-party notices are
retained in each kit.

Collection-owned source and documentation use GPLv3 only with the FM1 SDK
linking exception in [LICENSE.md](LICENSE.md). The SDK and separately licensed
components retain their own terms. See the combined kit's
[license](games/arcade/LICENSE.md) and
[component terms](games/arcade/THIRD_PARTY.md).

This collection is not an official M-VAVE product.
