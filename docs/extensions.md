# Roadmap

## Next integration work

- Validate the K151 adapter under audio load. Check memory, timing, interruption and fallback to existing display code.
- Add gaze arbitration and personality presets with bounded blink timing and movement. Local state remains authoritative.
- Add motion markers with explicit handling of skipped frames, loops and cancellation. Preview playback must stay free of physical side effects.
- Add safe-area inspection, keyframe editing and validated asset export to the current WASM gallery. Test multilingual font fallback, right-to-left shaping and long captions.

## Additional devices and distribution

Sample dual displays from one clock and measure skew. Consider per-row visible intervals for complex masks and separate low-detail backends for monochrome and e-paper panels. Include burn-in offsets in the layout budget. Drivers own power and brightness.

Future content packs need a versioned manifest, capability checks, integrity verification, resource limits and rollback. The current offline catalog is a review artifact. Skin sharing and personal preferences require separate authorization and deletion controls. See the [emotion plan](emotion-model.md) for inference work.
