# FM-1 Games

A collection of games for the M-VAVE FM-1's own screen, keys and audio output.
Each game lives in `games/<name>/` with its source, build/install tools, tests
and documentation. Games currently install as separate firmware images.

| Game | Status | Details |
| --- | --- | --- |
| [Invaders](games/invaders/INVADERS.md) | Implemented and installed | Arcade shooter with music, effects and physical key controls. |
| [Pulsefall](games/rhythm/README.md) | Implemented | Four-lane vertical rhythm game, original soundtrack, Normal/Hard charts and sample-clock scoring. |

## Working on a game

Start in the game's directory. Invaders includes its matching M-VAVE source
and binary SDK, so its original build scripts work without path changes:

```powershell
cd games/invaders
./sdk/Build.ps1 -FirmwareOnly -Toolchain 'C:/JL/pi32'
./tools/Build-InvadersPreview.ps1
```

See [Invaders' guide](games/invaders/INVADERS.md) for controls, dependencies,
tests and installation details. Build outputs, downloaded compilers, device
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
