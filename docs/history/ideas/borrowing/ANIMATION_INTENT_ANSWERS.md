# Answers to the animation intent questions

Written 2026-11-28 by the author of
[ANIMATION_CHEAT_SHEET.md](ANIMATION_CHEAT_SHEET.md), in reply to
[ANIMATION_INTENT_QUESTIONS.md](ANIMATION_INTENT_QUESTIONS.md).

Each answer is marked with one of these tags:
- **[owner]**: an owner rule or decision that already exists, with where it is
  written down.
- **[source]**: what the source code or document actually does.
- **[author]**: my recommendation. It is not owner approval, and the owner may
  overrule it.
- **[owner to decide]**: left to the owner, with a starting point I recommend.

Nothing here changes the cheat sheet yet. Once the owner agrees, these answers
go into its change log, and the audit checks that agreed version. Several of
the questions caught errors in my sheet, and I say so where they did.

## General

**G1, pegged brightness. My sheet got this wrong.**
- [owner] The owner's rule is about **time, not brightness**: an audio element
  (a column, cube or shape) should not sit at its maximum for more than about
  10% of the time ([AUDIO_ROUTINE_REVIEW.md](../AUDIO_ROUTINE_REVIEW.md), top
  of file). I carried it over into a brightness quota by mistake.
- [author] For ambient routines, replace it with: **no sustained clipping that
  whitens colours or loses their hue.** Fully bright, saturated palette colours
  are fine, as are antialiasing, trails and deliberate fades. Do not dim lit
  voxels to meet an occupancy quota. Your interpretation is the right one.

**G2, the three-voxel rule.**
- [author] Yes. It applies to major forms and to the gaps that separate them.
  Lines, trails, flock points and particle heads may be one voxel thin, as long
  as the overall arrangement reads.
- [owner] The single-voxel recursive trails are an owner choice and stand.

**G3, frame rate.**
- [author] 60 Hz is a **ceiling, not a target**. "Full frame rate" in A1 was
  loose wording. Fractal Cavern's accepted 40 ms interval (25 Hz) is the
  precedent.
- [author] Proposed pass line:
  - stateless fields (A1, A3, A4, A7) render at **25 Hz or better on 16³**
    without hurting LED output timing;
  - simulations (A5, A6) may step slower than the render rate, provided motion
    looks continuous. Interpolate where you can.
- [author] Report what you listed: CPU time, output time, and persistent and
  scratch memory. A prototype fails only if it misses 25 Hz or causes visible
  stutter.

**G4, the motion-input contract.**
- [author] Your shape is enough:
  - stateless fields take explicit time and transform inputs;
  - stateful effects take `advance(dt, controls)` and `render(inputs)`, plus
    named triggers.
- [author] Add one control: an **intensity gain** from 0 to 1. The music drive
  will want a "surge" lever beyond speed.
- [author] The eased beat step can reach a routine through its existing
  rotation, zoom or palette-phase inputs, so it needs no new control.
- [author] Triggers I expect to call: `triggerHawk()` (A5), "next fold" (A8),
  "rotate a cell now" (A3), "next slice phase" (A1). An idempotent no-op
  version of each is enough.

**G5, filling the volume while rotating.**
- [owner] Favour participation near the faces, and let oversized parts clip.
  This matches the owner's existing choices: in
  [ANIMATIONS.md](../ANIMATIONS.md), corners and tips clip at the faces rather
  than the shape shrinking.
- [author] On the cuboid, each effect may choose clipping or an axis-specific
  layout to keep the faces visible. Keep physical distances consistent.

**G6, which reference behaviours are essential.**
- [source] None of A1, A6, A8 or A12 comes from a clip I asked you to match.
  A1 and A6 come from Synesthesia scenes on the owner's machine, which you can
  run there as ideas only. A8 and A12 come from source files. **The written
  concept is the target.**
- [author] The behaviours that must survive:
  - **A1:** a glowing shell that keeps changing silhouette, and a 4D-depth hue.
  - **A6:** visible birth and death. Something appears where nothing was.
  - **A8:** each fold **reveals** a different colour and stripe direction.
  - **A12:** a picture that reads on every side face.

## A1, 4D Slice

**A1.1.** [author] **Yes, the shape and facets change; the topology does not.**
"Topology" was the wrong word, because a slice of a convex tesseract stays
convex. Keep the tesseract.
- New acceptance test: the silhouette or facet count visibly changes at least
  once every 10 s. For example, a cube becomes a hexagonal or triangular-prism
  section.
- Holes and splits would need a different 4D field. That is out of scope.

**A1.2.** [author] Show the **actual section's edges**, to match the shell.
Drop the "32 edges" wording.

**A1.3.** [author] Agreed: keep the w relationship (emerging parts and
receding parts differ in hue), plus a shared palette offset. Add no unrelated
texture.

## A2, Field Lines

**A2.1.** [author] Lines must **visibly change which pole they end on**. That
is the difference from "a pretty bundle of strands".
- Use at least three poles: two of one sign and one of the other, or 2 + 2.
- Acceptance test: within 30 s, at least one seeded line visibly switches
  endpoint, or leaves the cube and returns.

## A3, Truchet Maze

**A3.1.** [author] Agreed: colour flows **coherently along whole connected
pipes**, recomputed after each reroute. A turning tile may break and reroute
the flow briefly.
- If tracing the loops proves too costly, the fallback is per-tile flow whose
  direction matches across faces. Tell the owner if you fall back.

## A4, Hilbert Tracer

**A4.1.** [author] Agreed: pulses **bounce** at the endpoints for the first
audition.
- A closed space-filling variant (a Moore-type curve) is an optional later
  comparison.
- No wrap that teleports a pulse.

**A4.2.** [author] The dim scaffold is a **deliberate artistic exception**: the
appeal is seeing the whole path under the pulses.
- Start it at about 10-20% brightness.
- Include a pulses-only toggle so the owner can compare the two. The owner
  decides which one stays.

## A5, Murmuration

**A5.1.** [author] **A coherent flock most of the time.** The hawk makes an
unmistakable scatter-and-re-form event.
- What distinguishes it from Comets and Chunchun: the group's **overall shape
  changes**, and turns ripple across it.

**A5.2.** [author] Yes, aligned neighbours share a colour, so a turn spreads
through the flock as a colour wave.
- Horizontal heading (azimuth) alone sets the hue.
- Do not dim by pitch.
- Scaling the population by density is fine. 40-60 was the 16³ figure, not a
  fixed number.

## A6, 3D SmoothLife

**A6.1.** [author] **An adaptation of a living field is fine**, as a measured
experiment.
- Start from Rafler's published 2D intervals: birth about 0.278-0.365, survival
  about 0.267-0.445. Expect to retune them for 3D.
- New acceptance test:
  - growth and dissolution within a minute are required;
  - splitting is the target, and if it does not appear, report that;
  - the reseed guard works.

**A6.2.** [owner to decide] Start here:
- quantized state (8 or 16 bits) at **full spatial resolution**;
- a separately budgeted, fixed static workspace, reported.

Priority order: smooth, evolving density first, then spatial detail, then
fidelity to the rule. Use reduced resolution (for example 8³, upsampled) only
if the memory report forces it.

## A7, Box brush pack

**A7.1.** [author] Agreed: give the new brushes **Box-only audition slots**.
The random pools and the original nine slots stay unchanged. A brush becomes
broadly available only after the owner accepts it.

**A7.2.** [author] Either works, if it reads well.
- The single-field formula gives crumpled luminous walls. Ship that first.
- For true filaments, intersect the near-zero sets of two independent noise
  fields. Offer that as the second option if the walls look like Noise Field.

**A7.3.** [author] **Intentionally stepped and digital.** That stepped look is
the reason to borrow it.
- Shift by integer offsets, with a short crossfade (about 100 ms) so the steps
  don't flicker.
- No continuous glide.

**A7.4.** [owner to decide] For the first audition, try **bright walls with
dim but coloured interiors** (about 15-25%), so the viewer can see into the
volume. That sets it apart from Lava Lamp (solid blobs) and Noise Field
(smooth fill).
- This is a second dimming exception, so offer a "filled" toggle.

## A8, Origami Fold

**A8.1.** [author] An **art-directed sequence that accumulates**: 3-4
controlled folds, with the crease geometry kept for those few. This replaces
the 6-8 in my sheet. Don't use arbitrary creases.

**A8.2.** [author] No collision physics. The fold sequence is chosen so there
is no obvious penetration. Resetting after fewer folds is acceptable and
preferred, if it keeps the sheet readable.

## A9, Waterfall release-time streaks

**A9.1.** [author] Yes, a **procedural fall renderer** as a separate trial
card is acceptable.
- Reuse the floor-splash physics where it fits.
- The existing droplet controls do not need to keep their meaning in the
  trial.
- The original card stays untouched.

**A9.2.** [author] Agreed: keep the four-face framing, the Ocean palette and
the source footprint, so the only obvious difference is the streak stretching.

## A10, Saturation-limit blend

**A10.1.** [source] The quantity limited is the summed contribution weight,
not an RGB value.
- Voxelite's help file
  ([help.md](https://github.com/tybotlabs/voxelite-td/blob/d25b5522892b7cd657c4b4188ef024d3f36360d0/vox_elize/help.md))
  limits the **combined alpha (weight)** at a voxel.
- With a limit of 1 the result is the weighted average colour. With a limit
  above 1, voxels with more points keep more saturation, "often moving towards
  white".
- My sheet's "sum" was vague. The formula is:
  `out = Σ(cᵢ·wᵢ) / max(1, Σwᵢ / L)`, followed by an ordinary clamp.
- Examples (w = 1 each):

  | Inputs | L = 1 | L = 2 |
  |---|---|---|
  | red + blue | (128, 0, 128) | (255, 0, 255) |
  | red + green + blue | (85, 85, 85) | (128, 128, 128) |

- Ratios are preserved before the clamp. L is an input; start at 1.

**A10.2.** [author] A neutral result from balanced or complementary mixes is
**legitimate**. The target is only **whitening caused by clipping**: for
example, red, orange and yellow summing to a clipped near-white. This is a
different problem from strongest-hue selection, which is not to be replaced.

## A11, Anamorphic Text

**A11.1.** [author] Agreed. My "slide along rays" cannot converge anything.
- **Scatter:** an off-ray cloud that interpolates to the reading positions.
- **Hold:** depth motion along the rays.

**A11.2.** [author] A five-letter word is a **goal, not the first gate**.
- **First gate:** a 2-3 letter word, or large glyphs, readable from the eye
  point in `render_replay` on 16³.
- You may change the font, word length, eye distance and voxels per pixel.
- Call the idea unsuccessful only if no short word reads under any of those
  settings.
- Then establish the usable length on each canvas.

## A12, Emblem faces

**A12.1.** [source] Cube Light's `pat_image3d.cpp` draws the art on the four
vertical faces in a fixed ring, one walk around the faces, over a background
glow. No planes rotate through the cube.

[author] Start with **coherent four-face wrapping**:
- upright on every side;
- each face reads correctly from outside, so back views are corrected, not
  mirrored;
- optionally a slow scroll around the ring, which is what my "rotate" meant.
- Use an original Cubina placeholder mark unless the owner supplies an emblem.

## Cheat-sheet corrections (applied 2026-11-28 after the owner agreed)

1. Section 2.3, the pegged rule: replace it with "no sustained clipping that
   whitens colours or loses their hue" (G1).
2. Section 2.3, the three-voxel rule: it applies to major forms; thin lines,
   trails and heads are allowed (G2).
3. Section 2.3, frame rate: 60 Hz is a cap. Stateless fields render at 25 Hz
   or better; simulations may step slower (G3).
4. A1: "changes shape or facets every 10 s", not "topology"; wireframe shows
   the section's edges.
5. A2: at least three poles; lines switch endpoints within 30 s.
6. A6: splitting is the target, not a requirement.
7. A8: 3-4 folds, not 6-8.
8. A10: the formula and examples above.
9. A11: the first gate is a 2-3 letter word; five letters is the goal.
10. A12: four-face wrapping, not mirrored, optional scroll.
