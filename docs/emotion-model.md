# Optional emotion classification

The Python package defines the [eight labels](../schema/labels.json). A trained classifier remains future work. Device states, authorized motion, touch, notifications and setup follow explicit events.

| ID | Cue | Usage |
|---|---|---|
| 0 | neutral | Clear semantic styling when uncertain |
| 1 | happy | Celebrate good news |
| 2 | caring | Offer support |
| 3 | surprised | Respond to unexpected news |
| 4 | curious | Invite more detail |
| 5 | shy | Receive a compliment |
| 6 | proud | Acknowledge a completed task |
| 7 | sad | Convey mild disappointment without pressuring the user |

Consider a stable phrase, speaker and optionally the previous turn in the same session. Skip quoted instructions, tool output, verbatim reading and unstable fragments. Calibrate by class, expire stale work and isolate policy state by device, session and turn. Keep inference off the audio path.

Compare multilingual encoders, distillation and quantized ONNX with a provisional distribution target near 50 MB. Report weights, tokenizer size, resident memory, peak concurrency, cold start, p50/p95 latency, per-language macro-F1, class recall, confusion and fallback rates. Split translations by semantic source. Use synthetic or authorized samples and review ambiguous labels.

Version label order, tokenizer, quantization, thresholds, evaluation and checksum together. A mismatch should disable inference while preserving local animations.
