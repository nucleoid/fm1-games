# Pulsefall

A standalone four-lane, vertical-scrolling rhythm game for the M-VAVE FM-1.
Includes **Neon Current**, an original 128 BPM electro track with a four-beat
count-in and 32 bars of music. Normal and Hard charts include taps and, on
Hard, simultaneous chords. No computer or music download is needed to play.

Inspired by [RhythmStrike](https://store.steampowered.com/app/3803270/RhythmStrike/).
Music, charts and game artwork here are original; no assets from that game
are included. Pulsefall and Invaders install as separate firmware images.

## Controls

Tap notes when they reach the coloured line near the bottom of each lane.

| Control | Action |
| --- | --- |
| Two bottom-row keys at each end | Lanes 1-4, left to right |
| PLAY | Start, pause/resume, retry from results |
| REC | Restart with a new count-in |
| HOME | Return to menu |
| OCT - / + on menu | Switch Normal / Hard |
| K1 on menu or pause | Timing offset, -150 to +150 ms in 5 ms steps |
| MASTER knob | Volume; fully down mutes |

The lane keys are the two outermost bottom-row (white) keys at each end of the
keyboard; their LEDs stay lit. The upper-row keys are unused. Holding
one does not retrigger: release and tap again for each note.

Perfect is within approximately 45 ms, Great within 90 ms and Good within
140 ms. Extra lane presses during the song break the combo and cost points.
Count-in practice taps are free. There is no mid-song failure: finish to see
accuracy, rank, judgement counts, maximum combo and score. Best score lasts
until power-off, across both difficulties. Positive timing offset compensates
for consistently late taps; start at zero.

## Timing and audio

The 44.1 kHz audio sample counter is the song clock. Sound and chart timestamps
use the same exact rational 128 BPM grid. Display updates do not advance time.
Pause freezes the clock and fades audio; retry resets chart and song together.
Music uses locally synthesized drums, bass, lead and arpeggios, with judgement
sounds. LCD transfers reuse the existing 16-row DMA compositor; input continues
while transfers are in flight. No game saves or user-flash writes during play.

## Build and simulator

Run inside this directory in Windows PowerShell:

```powershell
./sdk/Build.ps1 -FirmwareOnly -Toolchain 'C:/JL/pi32'
./tools/Build-PulsefallPreview.ps1
```

Firmware requires JieLi Windows toolchain 2.5.3, verified against the SDK's
manifest. The simulator downloads WASI SDK 27 if necessary; set FM1_WASI_SDK
to reuse an existing installation. Download links are in UPSTREAM_README.md.

- Firmware: build/dx7/generated/FM1_OFFICIAL_OPEN.fwsc
- Standalone simulator: build/preview/Pulsefall.html
- Memory checks: build/dx7/firmware-report.json and package-report.json

Open the simulator directly in a browser. D F J K are lanes; Enter starts or
pauses, R retries, Esc opens the menu and arrow keys change difficulty. Sound
starts after your first interaction. This HTML has no USB access and does not
install firmware.

## Tests

After the web build, use your WASI compiler to build and run the C tests:

```powershell
$cc = "$env:FM1_WASI_SDK/bin/clang.exe"
& $cc -std=c11 -Wall -Wextra -Werror -I app app/rhythm.c tests/rhythm_test.c -o build/rhythm-test.wasm
& $cc -DFM1_HOST_TEST -std=c11 -Wall -Wextra -Werror -I app -I sdk/include app/rhythm_audio.c tests/rhythm_audio_test.c -o build/rhythm-audio-test.wasm
node tests/run-unit-tests.cjs
node tests/rhythm_simulator_test.cjs
```

For an automatically downloaded compiler, FM1_WASI_SDK can point to
build/tools/wasi-sdk-27.0-x86_64-windows.

Tests cover scoring-window boundaries, chords, calibration, stray taps,
double-hit prevention, misses, results/retry; sample-clock pause/resume/reset;
full-track non-clipping stereo audio and end silence; and complete Normal/Hard
autoplay through the SDK simulator with perfect results, held/unused-key
checks and unchanged simulated flash.

## Installation status

Installed on the connected FM-1 on 2026-11-29 NZ time, replacing Invaders.
Vendor update completed and verified the build after reboot. An independent
reconnect also confirmed identity FM-1_8000014 and the expected build hash:

- Build: f1f7efafcf7f8742ffd64beb355c027c1871c62d92e3522b01ad3c2106816c94
- Package SHA-256: a3806bc3ab29d820faaa2f34ddc82605aab883cdc3c735bed99caeb798c20d36
- App image: 433324 bytes; fixed flash layout and SRAM/BLE/USB checks passed.

Physical listening, visual latency and gameplay feel still need user feedback.
Builds do not flash automatically. The separate Windows installer is:

```powershell
node tools/device-maintenance.cjs inspect
node tools/device-maintenance.cjs install-authorized-no-backup
```

The install command explicitly replaces firmware without backing up user data;
keep anything you want to return to first. It is pinned to the tested package
hash. A changed game must be rebuilt, tested and reviewed before updating that
pin. Receipts and device logs are local under build/ and are not committed.
Invaders remains available in ../invaders to build and reinstall separately.

## Upstream and licenses

The matching M-VAVE source/binary SDK kit is retained from commit
4c7496daac04a95ff10d1afdcc8f9ead2dbabc41. SDK files, flash layout limits and
vendor validation checks are unchanged. The instrument LCD renderer is
replaced; original SDK control dependencies remain linked. See LICENSE.md,
THIRD_PARTY.md and the original UPSTREAM_README.md. Matching source and
build/install scripts accompany the game. Preserve applicable licenses and
provide corresponding source when distributing builds.
