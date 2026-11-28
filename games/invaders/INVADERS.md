# FM1 Invaders

Dedicated game firmware based on M-VAVE's FM1 Open V14 SDK. Boots into a
Space Invaders style shooter on the device's 240 x 240 LCD. This build replaces
the instrument screen; it has no switch back to the synth UI.

## Controls

- PLAY or HOME: start, pause, resume, restart after game over.
- Far left key only: left.
- Far right key only: right.
- Key immediately inward from either movement key: hold to fire.
- Other keys, OCT buttons and encoders do not move or fire.
- REC: one bomb per wave, clears enemy shots and the lowest enemy row.
- MASTER knob: volume (fully down mutes).

Three lives, destructible shields, accelerating formations and increasing
enemy fire. Best score lasts until power-off. No game saves or flash writes.
Original looping arcade music plus laser, alien-hit, player-hit, bomb,
wave/start and game-over effects. Pausing fades audio to silence. Synthesis
runs at 44.1 kHz in the device's audio interrupt, without samples or flash
writes. Control-to-audio event counters avoid shared mutable voice state.

## Local artifacts

- `build/preview/FM1-Invaders.html`: standalone desktop simulator. Open directly
  in a browser; arrow keys, Space, B and Enter. Uses the same C game and SDK
  simulator as the firmware source, with embedded WebAssembly. No USB access.
- `build/dx7/generated/FM1_OFFICIAL_OPEN.fwsc`: locally built device firmware.
- `build/dx7/firmware-report.json`: SDK link and memory checks.
- `build/dx7/package-report.json`: verified fixed flash layout.

Installed on the connected FM-1 on 2026-11-29 NZ time, initially replacing `FM-1_701`.
The user explicitly approved installation and declined backing up existing data.
Vendor updater completed both transfer stages and verified the installed build
hash after reboot. A separate reconnect confirmed identity `FM-1_8000014`, build
`d7728d1b81282c9b7d8522549ba0a358fa549842cb72b096ada02fddfc7e3218`
after the audio and four-key control update.
The Windows MIDI port is now named `USB-Midi`. Installation evidence is in
`build/device/audio-install.log`, `install-receipt.json` and `identity.json`.
The user confirmed the initial silent game works. The audio update passed
software tests and the device's post-reboot hash check; listening on the physical
device still needs user confirmation. The previous silent firmware is retained
at `build/device/FM1-Invaders-silent.fwsc`.

## Rebuild

Run from the repository root in PowerShell. Firmware requires the vendor's
JieLi 2.5.3 toolchain; the SDK verifies its hashes before building.

```powershell
./sdk/Build.ps1 -FirmwareOnly -Toolchain 'C:/JL/pi32'
./tools/Build-InvadersPreview.ps1
```

The preview script downloads and verifies WASI SDK 27 if needed. These outputs
are local builds. Follow upstream's matching-source distribution requirements
and retain LICENSE.md / THIRD_PARTY.md when distributing firmware or simulator.
No SDK files, flash layout limits or SDK validation checks were modified.

## Verification

```powershell
./build/tools/wasi-sdk-27.0-x86_64-windows/bin/clang.exe -std=c11 -Wall -Wextra -Werror -I app tests/invaders_test.c -o build/invaders-test.wasm
node -e "const fs=require('fs');const {WASI}=require('node:wasi');const w=new WASI({version:'preview1'});w.start(new WebAssembly.Instance(new WebAssembly.Module(fs.readFileSync('build/invaders-test.wasm')),{wasi_snapshot_preview1:w.wasiImport}));"
node tests/invaders_simulator_test.cjs
node tests/invaders_controls_test.cjs
./build/tools/wasi-sdk-27.0-x86_64-windows/bin/clang.exe -DFM1_HOST_TEST -std=c11 -Wall -Wextra -Werror -I app -I sdk/include app/invaders_audio.c tests/invaders_audio_test.c -o build/invaders-audio-test.wasm
node -e "const fs=require('fs');const {WASI}=require('node:wasi');const w=new WASI({version:'preview1'});w.start(new WebAssembly.Instance(new WebAssembly.Module(fs.readFileSync('build/invaders-audio-test.wasm')),{wasi_snapshot_preview1:w.wasiImport}));"
```

Core tests cover movement boundaries, start/pause, bombs, collisions, wave
transition, immunity, loss/restart, shield damage, invasion and 100,000 steps.
SDK simulator tests cover the rendered title, start/pause, gameplay inputs and
unchanged simulated flash. Physical LCD performance and button response still
need user verification on the installed game.
