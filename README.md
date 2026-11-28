# FM-1 Games

A collection of games for the M-VAVE FM-1's own screen, keys and audio output.
Each game lives in `games/<name>/` with its source, build/install tools, tests
and documentation. Games currently install as separate firmware images.

| Game | Status | Details |
| --- | --- | --- |
| [Invaders](games/invaders/INVADERS.md) | Implemented and installed | Arcade shooter with music, effects and physical key controls. |
| [Pulsefall](games/rhythm/README.md) | Implemented and installed | Four-lane vertical rhythm game, original soundtrack, Normal/Hard charts and sample-clock scoring. |

## Pulsefall

The current playable version includes **Neon Current**, an original 128 BPM
electro track, with a four-beat count-in and 32 bars of music. Both Normal and
Hard charts are available. It runs on the FM-1 itself, with synthesized music
and sound effects, timing judgements, combos, accuracy and a results screen.

Use the **two bottom-row white keys at each end** of the keyboard: the left
pair controls lanes 1–2 and the right pair lanes 3–4, reading left to right.
Their LEDs stay lit; the upper-row keys are unused.

| Control | Action |
| --- | --- |
| PLAY | Start, pause/resume, retry from results |
| REC | Restart the current track |
| HOME | Return to the menu |
| OCT − / + on the menu | Switch Normal / Hard |
| K1 on the menu or while paused | Adjust timing offset |
| MASTER | Volume |

There is currently **one track**: “Play to retry” replays it. More tracks,
a track selector and results-screen advancement are planned; they are not
part of this version yet.

See the [Pulsefall guide](games/rhythm/README.md) for building, testing,
installation and the standalone desktop simulator. On desktop, use D F J K
for the four lanes and Enter to start or pause.

## Installing games

To install a game, just plug your FM-1 into your computer via USB, turn it on,
and ask your coding agent to install the game you'd like from this repository.

For example: **“Install Pulsefall from https://github.com/nucleoid/fm1-games
on my connected FM-1.”**

## Working on a game

Start in the game's directory. Both games include matching M-VAVE source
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
implementation establishes what needs to be shared. There is no multi-game
device launcher yet.

## Upstream and licensing

Invaders is based on [m-vave/fm1_open](https://github.com/m-vave/fm1_open), commit
`4c7496daac04a95ff10d1afdcc8f9ead2dbabc41`. Original source, SDK manifests,
copyright notices, licenses and third-party notices are retained inside its
directory. [License](games/invaders/LICENSE.md) and
[component terms](games/invaders/THIRD_PARTY.md) apply to the relevant files.
Both games retain matching SDK/source kits so their builds remain independent.
New collection-owned source and documentation use GPLv3 only with the FM1 SDK
linking exception in [LICENSE.md](LICENSE.md). Separately licensed components
retain their own terms; the binary SDK's proprietary source is not supplied.
This collection is not an official M-VAVE product.
