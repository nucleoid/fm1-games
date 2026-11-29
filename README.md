# FM-1 Games

A collection of games for the M-VAVE FM-1's own screen, keys and audio output.
Each game lives in `games/<name>/` with its source, build/install tools, tests
and documentation. **[FM1 Arcade](games/arcade/README.md)** installs all three
games together, with a startup chooser. Turn **SELECT** to choose a game, then press
**PLAY**. Hold **HOME** to return to the chooser. Games keep their progress
until power-off, and Invaders/Pulsefall return paused when reopened.

| Game | Status | Details |
| --- | --- | --- |
| [Invaders](games/invaders/INVADERS.md) | Implemented and installed | Arcade shooter with music, effects and physical key controls. |
| [Pulsefall](games/rhythm/README.md) | Implemented and installed | Four-lane vertical rhythm game, original soundtrack, Normal/Hard charts and sample-clock scoring. |
| [Blackout](games/blackout/README.md) | Implemented and installed | Lights Out on all 27 piano keys. Solve 20 circuits by switching every light off. |

## Screenshots

<img src="docs/screenshots/arcade-chooser.png" alt="FM1 Arcade chooser with Invaders, Pulsefall and Blackout" width="320">

Actual game screens captured from the included SDK simulators, enlarged 2×.

| Invaders | Pulsefall | Blackout |
| --- | --- | --- |
| <img src="docs/screenshots/invaders-gameplay.png" alt="Invaders gameplay with alien formations, shields and laser shots" width="320"> | <img src="docs/screenshots/pulsefall-gameplay.png" alt="Pulsefall gameplay with four coloured note lanes and a combo counter" width="320"> | <img src="docs/screenshots/blackout-gameplay.png" alt="Blackout circuit 12 with the lit keys and move count" width="320"> |
| <img src="docs/screenshots/invaders-menu.png" alt="FM1 Invaders title screen and controls" width="320"> | <img src="docs/screenshots/pulsefall-menu.png" alt="Pulsefall track selection menu and controls" width="320"> | <img src="docs/screenshots/blackout-menu.png" alt="Blackout tutorial circuit and rules" width="320"> |

[Regenerate these screenshots](docs/screenshots/README.md).

## Pulsefall

The current playable version includes four original tracks, each with a
four-beat count-in, 32 bars of music, and Normal and Hard charts:

| Track | Tempo | Style |
| --- | --- | --- |
| Neon Current | 128 BPM | Electro pulse |
| Midnight Circuit | 112 BPM | Laid-back, syncopated groove |
| Glass Runner | 144 BPM | Bright arpeggios |
| Solar Drive | 160 BPM | Fast arcade energy |

It runs on the FM-1 itself, with synthesized music
and sound effects, timing judgements, combos, accuracy and a results screen.

Use the **two bottom-row white keys at each end** of the keyboard: the left
pair controls lanes 1–2 and the right pair lanes 3–4, reading left to right.
Their LEDs stay lit; the upper-row keys are unused.
Panel buttons also light when their actions are available: FX/SEQ and OCT
on the menu, SEQ on results, and PLAY/REC/HOME throughout.

| Control | Action |
| --- | --- |
| PLAY | Start, pause/resume, retry from results |
| REC | Restart the current track |
| HOME | Return to the menu |
| FX / SEQ on the menu | Previous / next track |
| SEQ on results | Start the next track |
| OCT − / + on the menu | Switch Normal / Hard |
| K1 on the menu or while paused | Adjust timing offset |
| MASTER | Volume |

On results, **PLAY retries** the same track and **SEQ starts the next track**.
After Solar Drive, next wraps back to Neon Current. Best scores are kept
separately for each track and difficulty until power-off.

See the [Pulsefall guide](games/rhythm/README.md) for building, testing,
installation and the standalone desktop simulator. On desktop, use D F J K
for the four lanes, Enter to start or pause, and left/right arrows to choose tracks.

## Installing games

To install a game, just plug your FM-1 into your computer via USB, turn it on,
and ask your coding agent to install the game you'd like from this repository.

For example: **"Install FM1 Arcade from https://github.com/nucleoid/fm1-games
on my connected FM-1."**

## Working on a game

Start in the game's directory. All games include matching M-VAVE source
and binary SDKs. To build Pulsefall:

```powershell
cd games/rhythm
./sdk/Build.ps1 -FirmwareOnly -Toolchain 'C:/JL/pi32'
./tools/Build-PulsefallPreview.ps1
```

The [Invaders guide](games/invaders/INVADERS.md) covers its corresponding build,
controls and tests. Build outputs, downloaded compilers, device
logs and local receipts stay out of Git. Building or testing does not flash
the device; the installer is a separate action.

New games get their own directory. Extract common platform code when a second
implementation establishes what needs to be shared. The combined launcher lives in `games/arcade/`.

## Upstream and licensing

Invaders is based on [m-vave/fm1_open](https://github.com/m-vave/fm1_open), commit
`4c7496daac04a95ff10d1afdcc8f9ead2dbabc41`. Original source, SDK manifests,
copyright notices, licenses and third-party notices are retained inside its
directory. [License](games/invaders/LICENSE.md) and
[component terms](games/invaders/THIRD_PARTY.md) apply to the relevant files.
All games retain matching SDK/source kits so their builds remain independent.
New collection-owned source and documentation use GPLv3 only with the FM1 SDK
linking exception in [LICENSE.md](LICENSE.md). Separately licensed components
retain their own terms; the binary SDK's proprietary source is not supplied.
This collection is not an official M-VAVE product.
