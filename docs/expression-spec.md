# Scenes v1 and animations v2

The [historical prototype](prototypes/k151/README.md) records design decisions. Editable scenes live under `assets/<group>/<id>.json`. Each has one [matching track](../assets/animations). The [label order](../schema/labels.json) is stable across locales.

| Group | Count | Source |
|---|---:|---|
| emotions | 8 | Semantic cue or explicit selection |
| states | 12 | Local call and system state |
| reactions | 9 | Touch, movement and power events |
| motions | 4 | Confirmed nod, shake, survey or dance |
| notifications | 10 | Typed notifications including separate alarm and meeting cues |
| setup | 3 | Host-owned setup pages |

The [scene schema](../schema/expression.schema.json) includes human-readable trigger, appearance and exit guidance. A duration of zero leaves the lifetime to state or action events. Neutral clears the semantic overlay. Only emotions have class IDs and classifier routing.

## Tracks

Each [v2 track](../schema/animation.schema.json) defines an ID, repeat policy, optional color, decoration, default pose and 2–64 keyframes. Times increase strictly from zero to at most 60 seconds. Interpolate using the destination frame's linear or default smoothstep easing. Loop endpoints must match. A one-shot holds its final pose until the event expires. Optional `step_ms` (1–1000 ms) samples the pose at the last whole step. Blink, breathing, icon timing and expiry keep their own clocks. Omit the field for continuous interpolation.

Resolve each eye independently from skin defaults, pose for both eyes, pose per eye, frame for both and finally frame per eye. Omitted properties resolve afresh on each keyframe. Width, height, corner radius, eyelids, curvature, opacity, tint and axis scale shape the contour. Gaze and spacing position the pair. Shift and rise use design pixels. Close, cut, breathing and blinking animate the lids and pose.

[Happy](../assets/animations/happy.json) uses curved eyes with two lifts. [Connecting](../assets/animations/connecting.json) keeps asymmetric eyes visible beneath a corner spinner. Review each scene for recognition, transitions, motion continuity and context. Keep thinking dots above the eyes and notifications clear of text. Setup pages can yield the entire surface.
