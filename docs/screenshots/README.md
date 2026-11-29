# Game screenshots

These are actual LCD framebuffer captures from the included SDK simulators,
not device photographs. The native 240×240 output is enlarged exactly 2× with
nearest-neighbour sampling. Gameplay inputs are replayed deterministically.

To regenerate, build each game's web simulator, then run from the repository root:

```powershell
node tools/capture-screenshots.cjs
```

Invaders shows live movement/fire; Pulsefall shows Glass Runner on Hard with
automated taps. Blackout shows circuit 12 after one move. The menu captures show each game's initial screen.

The Arcade capture shows the startup chooser from the combined firmware.

All captures include the battery gauge. The simulator supplies a fixed high
battery reading for these images.
