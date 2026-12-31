# Visual regression

## Classic animation checks

Run `python tools/compare_reference.py --quick` for 20 poses or omit `--quick` for all 309 samples across 43 tracks. Both runs work offline. The [reviewed frames](../tests/reference/take4/frames.png) were captured from the fourth K151 prototype before moving its poses into the animation catalog. The [index](../tests/reference/take4/frames.json) lists scene IDs and millisecond offsets in row-major order, with 18 columns of 320 × 240 frames. Each frame must retain at least 99% foreground mask intersection over union at luminance 95.

The blink holds, settled smiles and single head gestures intentionally differ from the original Canvas design. Use the historical comparison below for a renderer built against that design.

## Original port

![Original HTML, first native port and revised renderer](visual-comparison.png)

The columns show the K151 HTML v2 reference, the initial port and the revised renderer. Rows show happy at 260 ms, shy at 390, sad at 620, thinking at 390, connecting at 260, proud at 390, curious at 620 and surprised at 180. The crop spans rows 32–197.

## Historical baseline

The [reference](prototypes/k151/Aster-Faces.html) and native preview used Classic on black at 320 × 240 without host labels. Across 301 frames from 42 tracks, the mean intersection over union of foreground masks at luminance 95 improved from 64.90% to 97.85%. The lowest revised score was about 74.71% for survey at 3,780 ms. Thin closed eyelids are sensitive to antialiasing. This metric excludes color, continuity, setup pages and device behavior.

```sh
python tools/compare_reference.py --canvas-v2 --quick
node tools/capture_reference.cjs
python tools/compare_reference.py --canvas-v2
```

The quick check uses stored frames. The head-pat reference now uses the upper-right heart anchor. The capture script adjusts the heart translation in the original Canvas drawing while preserving its shape and eye motion. The original muted pose never blinked. Full capture keeps that historical frame and also produces a revised muted reference at 3,780 ms using the original Canvas idle eyelid motion. The current comparison uses the revised blink at that timestamp and the reviewed upper-right heart for head pats. Other scenes retain the original references. Alarm has no historical equivalent. Full capture requires playwright-core and a Chromium executable at `CHROME_BIN`. Full results go to `build/reference/scores.json`. The full thresholds are 96.5% mean and 70% per frame. Quick checks require 93% except for the closed-eye case at 70%.

## Studio parity

Run `node tests/integration/wasm.cjs` after building both targets. It checks the actual embedded binary and compares RGB565 output before host composition for each scene and the dialogue on every skin and panel. It compares each backend to its own native output. Use Studio’s split view to review intentional edge coverage differences between backends. The three setup cases check that the engine yields a blank surface. The test permits up to eight differing pixels per frame for cross-target rounding. CTest covers status and frame composition separately. Review the gallery in a browser to inspect captions, masks and motion. Hardware validation remains separate.
