# Pulsefall

A standalone four-lane, vertical-scrolling rhythm game for the M-VAVE FM-1.
Includes four original tracks, each with a four-beat count-in and 32 bars of
music. Normal and Hard charts include taps and, on
Hard, simultaneous chords. No computer or music download is needed to play.

Inspired by [RhythmStrike](https://store.steampowered.com/app/3803270/RhythmStrike/).
Music, charts and game artwork here are original; no assets from that game
are included. Pulsefall and Invaders install as separate firmware images.

| Track | BPM | Approximate length including count-in and ending |
| --- | --- | --- |
| Neon Current | 128 | 63 seconds |
| Midnight Circuit | 112 | 72 seconds |
| Glass Runner | 144 | 56 seconds |
| Solar Drive | 160 | 51 seconds |

Each has its own melody, arrangement and lane patterns. Use FX/SEQ on the
menu to select a track. On results, SEQ starts the next track; PLAY retries.
Next wraps from Solar Drive to Neon Current.

## Controls

Tap notes when they reach the coloured line near the bottom of each lane.

| Control | Action |
| --- | --- |
| Two bottom-row keys at each end | Lanes 1-4, left to right |
| PLAY | Start, pause/resume, retry from results |
| REC | Restart with a new count-in |
| HOME | Return to menu |
| FX / SEQ on menu | Previous / next track |
| SEQ on results | Start next track with a fresh count-in |
| OCT - / + on menu | Switch Normal / Hard |
| K1 on menu or pause | Timing offset, -150 to +150 ms in 5 ms steps |
| MASTER knob | Volume; fully down mutes |

The lane keys are the two outermost bottom-row (white) keys at each end of the
keyboard; their LEDs stay lit. The upper-row keys are unused. Holding
one does not retrigger: release and tap again for each note.

Panel backlights show which buttons work on the current screen. PLAY, REC
and HOME stay lit. The menu also lights FX/SEQ for tracks and OCT −/+ for
difficulty; results light SEQ for next track. Inactive panel buttons turn off.

Perfect is within approximately 45 ms, Great within 90 ms and Good within
140 ms. Extra lane presses during the song break the combo and cost points.
Count-in practice taps are free. There is no mid-song failure: finish to see
accuracy, rank, judgement counts, maximum combo and score. Best score lasts
until power-off, separately for each track and difficulty. Positive timing offset compensates
for consistently late taps; start at zero.

## Timing and audio

The 44.1 kHz audio sample counter is the song clock. Sound and chart timestamps
use the same exact rational grid at the selected track's BPM. Display updates do not advance time.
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
pauses, R retries, Esc opens the menu, up/down change difficulty and left/right
select tracks (right also advances from results). Sound
starts after your first interaction. This HTML has no USB access and does not
install firmware.

## Tests

After the web build, use your WASI compiler to build and run the C tests:

```powershell
$cc = "$env:FM1_WASI_SDK/bin/clang.exe"
& $cc -DFM1_HOST_TEST -std=c11 -Wall -Wextra -Werror -I app -I sdk/include app/rhythm.c app/rhythm_songs.c tests/rhythm_test.c -o build/rhythm-test.wasm
& $cc -DFM1_HOST_TEST -std=c11 -Wall -Wextra -Werror -I app -I sdk/include app/rhythm_audio.c app/rhythm_songs.c tests/rhythm_audio_test.c -o build/rhythm-audio-test.wasm
node tests/run-unit-tests.cjs
node tests/rhythm_simulator_test.cjs
```

For an automatically downloaded compiler, FM1_WASI_SDK can point to
build/tools/wasi-sdk-27.0-x86_64-windows.

Tests cover scoring-window boundaries, chords, calibration, stray taps,
double-hit prevention, misses, results/retry; sample-clock pause/resume/reset;
four distinct full-track non-clipping stereo outputs and end silence; and complete Normal/Hard
autoplay through the SDK simulator with perfect results, held/unused-key
checks and unchanged simulated flash. All eight charts are exercised, along
with selection/wraparound, retry/next reset and per-track best-score isolation.

## Installation status

Installed on the connected FM-1 on 2026-11-29 NZ time, replacing Invaders.
Vendor update completed and verified the build after reboot. An independent
reconnect also confirmed identity FM-1_8000014 and the expected build hash:

- Build: 66c2e7af55f5f7f714cb650bd3d571bde47d17ac95bd63a3a913bb6a52d6892c
- Package SHA-256: bd31720587e8fcff4954300adafbb5c2fdf02fb3b676e59a50e14fe25c25c0c2
- App image: 434680 bytes; fixed flash layout and SRAM/BLE/USB checks passed.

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
