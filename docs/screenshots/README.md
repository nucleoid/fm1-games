# Game screenshots

These are actual LCD framebuffer captures from the included SDK simulators,
not device photographs. The native 240×240 output is enlarged exactly 2× with
nearest-neighbour sampling. Gameplay inputs are replayed deterministically.

To regenerate, build both games' web simulators, then run from the repository root:

```powershell
node tools/capture-screenshots.cjs
```

Invaders shows live movement/fire; Pulsefall shows Glass Runner on Hard with
automated taps. The menu captures show each game's initial screen.
