# Cubina: external projects and roadmap

## Purpose

Research the four supplied external projects against Cubina to identify useful code,
concepts, algorithms and development tools. Produce an evidence-backed inventory
and a proposed roadmap. The supplied scope is Apotheneum, Cube Light, SyNEThesia and Voxelite. See the [research index](README.md) for their reviewed source revisions and reports.

This investigation runs separately from the working chat, where audio data
processing and animation tuning continue. Implementation decisions will follow
that tuning work. Research reports may be developed now for the user to review
and ponder incrementally.

## Baseline and working boundaries

- Repository: `/Users/dberger/Projects/16Cube`.
- Starting animation checkpoint: `730a610`, "Add volumetric fractal and
  structured-motion animations". Confirm the actual revision when beginning.
- Audio firmware checkpoints immediately before it include `5ec73fb` and
  `c7f6db7`; inspect their current code rather than assuming older tuning notes
  describe current behavior.
- The audio-design intentions document and its index links were left outside
  the animation commit. Uncommitted files may contain useful context, but do
  not stage, commit, discard or overwrite them.
- Record the Cubina revision and dirty state used for analysis. If the main
  working chat continues changing source, compare against a stable recorded
  snapshot and reconcile relevant changes before final roadmap decisions.
- Read Cubina production code; do not change firmware, dependencies, deck,
  hardware settings, branches, or serial connections for this investigation.
- Write research output only under `docs/research/` unless the user redirects
  it. Other chats may be working in the same directory.
- Pin each external repository's analyzed revision. Keep upstream checkouts
  outside Cubina's production source tree.

## Cubina context to preserve

Start with `docs/README.md`, then the architecture documents (SYSTEM,
DATA_AND_AUDIO, HARDWARE, GRAPHICS and PALETTES), ANIMATIONS.md, STATE.md,
AUDIO_DESIGN_INTENT.md and relevant development/review notes. Source and board
configuration determine current behavior; prose and old auditions can be stale.

Important lessons from the design conversation:

- The sparse physical 3D cube is not a small opaque 2D screen. Interior light
  can be obscured; useful activity near the faces and readable negative space
  matter. Fine fractal detail often does not survive the resolution.
- Treat counts, emitter density, dimensions, particle sizes and reach as
  proportional to the configured canvas rather than hard-coding 16.
- Use the existing geometry, texture/shader, rotation, antialiasing and particle
  infrastructure. Geometry belongs in GeometryEngine. Identify which existing
  engine would be extended before recommending a separate implementation.
- Full source brightness is normally preferred; coverage, intentional trails,
  and explicitly selected artistic fades are separate considerations.
- Color identity and coherent movement help interpretation. Additive overlap
  that turns distinct colors white can destroy the effect. Palette eligibility
  is centralized, including restrictions on dark palettes.
- For audio, a change must have a recognizable relationship to what the user
  hears. Chaotic particle motion with weak volume/frequency modulation has
  repeatedly proved hard to read. Spatially anchored frequency colors, grouped
  beats, responsive volume envelopes and useful attack detection are stronger
  starting points. Do not confuse beats, detected attacks and volume.
- When adapting WLED or another reference, first trace actual controls,
  defaults, emission/lifetime rules, physics, palette and brightness behavior.
  Document departures instead of claiming fidelity from a similar-looking GIF.
- Distinguish accepted effects, experiments, disabled code and deleted trials.
  Avoid reintroducing failed ideas under different names without a new reason.
- Shared-engine changes require considering every existing caller and a
  concrete regression plan. Host tests establish behavior/bounds, not physical
  visual success or ESP32 performance.

The new animation checkpoint includes accepted Fractal Cavern and auditions
for recursive cube mice, the combined Fibonacci Scaffold/Spiral, Coprime Weave,
Prime Symmetry and matched Pinwheel comparison rendering. Their current details
are in ANIMATIONS.md and STATE.md. These are relevant to novelty comparisons.

## Investigation and deliverables

1. Map Cubina's relevant capabilities and constraints from current source,
   including both desktop and full-cube hardware variants.
2. For each supplied repository, inspect implementation and demonstrations:
   rendering/topology, geometry, particles/physics, textures/colors, audio DSP
   and events, timing/concurrency, memory, calibration, controls and tooling.
   Do not limit the review to README effect lists.
3. Publish a report per repository with pinned source links, verified findings,
   useful candidates and limitations. Provide useful intermediate findings
   as individual reviews are completed.
4. Build a cross-project inventory with: contribution; source evidence;
   equivalent/partial/missing Cubina capability; expected physical-cube value;
   code reuse versus concept adaptation; proposed Cubina integration point;
   CPU/memory/hardware implications; license/attribution considerations;
   confidence; and a specific audition or measurement to validate it.
5. Propose a prioritized roadmap after deduplication across repositories.
   Separate promising visual auditions, foundational improvements, tooling,
   already-covered ideas and poor fits. State dependencies and uncertainties.

The aim is a curated best-of for Cubina, not the largest possible effect list.
Add another project when the user supplies it.
