# Animation intent questions for the cheat-sheet author

Prepared 2026-11-28 by the animation session for the owner to take to the
author of [ANIMATION_CHEAT_SHEET.md](ANIMATION_CHEAT_SHEET.md).

The owner proposes: clarify the intent with the author first, then discuss
choices with the animation session and build selected animations in batches.
This document is that clarification handoff, not authorization to implement
every item or acceptance of the suggested defaults below.

Please answer by question ID. Distinguish requirements supported by a source
or an owner decision from your recommendations. If something is intentionally
left to the owner, say so and recommend a starting point. Do not invent prior
approval. Changes to an acceptance contract should ultimately be reflected in
the cheat sheet after the owner agrees.

I can choose ordinary engineering details: class names, integration schemes,
pool layout, numerical safeguards, sampling density and initial tuning values.
I do not need the owner or author to specify every parameter. The questions
below concern materially different visuals, ambiguous requirements, and
constraints that could otherwise make the later audit misleading.

The non-audio boundary, palette eligibility rules, opt-in shared-engine changes,
and the source-use restrictions are understood; I am not asking to relax them.

## General intent and acceptance

**G1 — What exactly is the pegged-brightness rule?**
Does it prohibit sustained arithmetic RGB clipping/white hotspots, or does it
also prohibit ordinary fully bright saturated palette colors? These are
different. The owner's prior direction has favored full source brightness,
with antialiasing, deliberate trails and specified artistic fades. Please
identify whether the 10% threshold is an agreed owner requirement or your
proposed heuristic, and define what is counted and over what duration.
My proposed interpretation is to prevent destructive clipping and loss of
color identity, not dim most lit voxels to enforce an occupancy quota.

**G2 — Does the three-voxel rule apply to major structures or every stroke?**
The sheet also specifies sub-voxel shells, thin paths and small flock points.
The owner explicitly selected single-voxel recursive trails. May lines and
particle heads remain thin when the larger arrangement is readable, while
three-voxel guidance applies to major forms and separated features?

**G3 — Is 60 Hz a ceiling or a mandatory measured frame rate?**
Most items specify a show cap, but A1 requires full frame rate. Some existing
effects have accepted lower rendering rates. What constitutes prototype
success versus a performance failure: measured render rate, simulation rate,
responsiveness, or a strict minimum? Please specify any item-specific hard
target. I will report CPU time, output time and persistent/scratch memory;
static RAM alone does not describe the whole footprint.

**G4 — What motion-input contract does the future audio work need?**
Is it sufficient for stateless fields to accept explicit time/transform inputs,
and for stateful effects to expose advance(dt, controls), render(inputs), and
named triggers such as triggerHawk()? Some effects cannot sensibly be rebuilt
from an arbitrary absolute time alone. Are any additional externally driven
controls essential beyond speed, scale/zoom, rotation, palette phase and the
explicitly named triggers? I will choose the actual C++ interface.

**G5 — What is the intended policy for filling the volume while rotating?**
Should first auditions favor substantial participation near the faces, allowing
oversized parts to clip, or must the entire object always fit? The owner has
repeatedly preferred face visibility over small objects buried in the center.
For the cuboid, may individual effects choose clipping or axis-specific layout
to preserve that visibility, while keeping physical distances consistent?
Hilbert's explicitly specified unequal axis spacing is already understood.

**G6 — Which reference behaviors are essential, rather than inspiration?**
For items whose appeal depends on a particular demonstration, please give the
clip/timestamp and the one or two behaviors that must survive the adaptation.
Especially useful: A1, A6, A8 and A12. If the written concept is sufficient and
no fidelity to a particular clip is required, say so. This avoids an attractive
but substantially different effect being mistaken for a faithful adaptation.

## A1 — 4D Slice

**A1.1 — Does “topology changes” mean changing facets and silhouette?**
A nonempty 3D section of a convex tesseract remains convex: it cannot split
into disconnected pieces or grow holes. Is the target a continuously changing
polytope, or do you actually want holes/splits and therefore a different 4D
field? I recommend keeping the tesseract idea and making changing shape/facets
the acceptance criterion unless a nonconvex effect is the desired attraction.

**A1.2 — Which wireframe is intended?**
The edges of the resulting 3D cross-section are not simply the tesseract's
original 32 edges intersected with the slice. Is the variant supposed to show
the actual section's edges, or a projected 4D wireframe? Those are distinct
effects. I recommend the actual section's edges to match the shell version.

**A1.3 — Should the color preserve identity through the morph?**
Must rotated-w coloring make newly emerging parts visibly different from
receding parts, or is it simply a cycling palette applied to the shape?
I would preserve the w relationship and apply a shared palette offset, rather
than introduce an unrelated moving texture that could hide the transformation.

## A2 — Field Lines

**A2.1 — What must “reconnect” look like?**
Is continuously bending a field between two moving poles enough, or must
lines visibly change which pole they terminate on? The latter needs a
multi-pole arrangement; a single positive/negative pair has only one endpoint
pair. Please identify the intended distinction from an attractive bundle of
curved strands. I can select the charges and integration defaults accordingly.

## A3 — Truchet Maze

**A3.1 — Is color flow required to follow entire connected pipes?**
Should a pulse/hue travel coherently across cell boundaries along a whole
connected loop, or is independently phased color within each tile acceptable?
Geometric connection is specified; global color direction and phase are not.
I recommend connected-path flow because it makes the maze's continuity visible,
accepting that a turning tile temporarily breaks/reroutes those connections.

## A4 — Hilbert Tracer

**A4.1 — What happens when a pulse reaches an endpoint?**
Should it reverse, fade and respawn, or traverse a connector closing the path?
An open Hilbert traversal does not automatically make a closed loop. A direct
wrap can visibly teleport a pulse. I recommend opposing/bouncing pulses for
the first audition unless endpoint re-emission is part of the intended look.

**A4.2 — Is the dim full-path scaffold essential?**
Is the attraction seeing the complete path underneath the pulses, or would
that background be optional so we can compare a cleaner pulses-only view?
The specification explicitly calls for a dim path; please confirm that this
is a deliberate artistic exception to the usual full-brightness preference.

## A5 — Murmuration

**A5.1 — How organized should the flock be most of the time?**
Is the desired baseline a recognizable coherent flock with brief disruption
and recovery, or continual turbulent milling? What visible difference from
Comets and Chunchun is most important? I recommend a coherent group for most
of the cycle, with the hawk producing an unmistakable scatter/re-form event.

**A5.2 — What should heading-based color communicate?**
Should neighboring birds share colors when aligned, with a turn propagating
through the flock as a color wave? Is horizontal heading sufficient for hue,
or must vertical motion change color too? I would avoid using pitch to dim
birds unless that brightness modulation is intentional. Population will be
scaled from a reference density, not fixed at 40–60 on every canvas.

## A6 — 3D SmoothLife

**A6.1 — Is exact SmoothLife behavior required, or a living-field adaptation?**
Are there particular 3D rules/intervals or a reference evolution you intend
us to reproduce? The brief does not supply numerical birth/survival intervals,
and translating a 2D rule to 3D need not preserve its behavior. May the first
version be a measured experiment in growth, splitting and dissolution, with
the rules tuned afterward, rather than promising all of those outcomes from
an assumed default?

**A6.2 — Which concessions are acceptable for the memory budget?**
At 16³, one float field is 16 KiB; the existing shared animation arena is 8 KiB,
and separable processing needs working storage too. Are quantized state,
reduced simulation resolution, or a separately budgeted fixed workspace
acceptable? Which matters most: full spatial detail, smooth evolving density,
or fidelity to a particular rule? I will measure and propose the actual memory
layout; this is a question about acceptable visual/algorithmic compromises.

## A7 — Box brush pack

**A7.1 — Should new brushes stay Box-only until auditioned?**
Adding shaders to a shared enum can unintentionally make them eligible in
random shape/audio material selection. I propose adding explicit Box audition
slots while leaving existing random pools and the original nine slots
unchanged. Is broad availability intended only after the owner accepts a brush?

**A7.2 — Are Ridged Veins meant to be filaments or walls?**
Thresholding near a zero contour of one scalar 3D noise field generally gives
thin surfaces. Do you want branching luminous threads, crumpled luminous
walls, or either if it reads well? A true vein/filament target may need a
different field construction from the single-field formula.

**A7.3 — Is the XOR lattice intentionally stepped and digital?**
Should integer-offset changes make crisp blocks jump, or should spatial/time
blending make the lattice glide? Either is implementable, but the former
deliberately differs from the smoothing normally sought in Cubina.

**A7.4 — Are Voronoi interiors filled or mostly dark?**
Do you intend fully colored cells with brighter boundaries, or glowing walls
with dark interiors so the viewer can see deeper into the volume? These give
very different displays on a sparse physical cube. Please recommend the first
audition's emphasis, especially relative to Lava Lamp and Noise Field.

## A8 — Origami Fold

**A8.1 — Must folds accumulate in one persistent sheet?**
Is the goal actual retained crease/facet geometry over six to eight folds,
or an art-directed sequence of hinged panels that suggests folding? Reusing
plane drawing alone does not establish persistent paper geometry. I recommend
starting with a few controlled, cumulative folds rather than arbitrary creases
that rapidly turn the sheet into an unreadable stack at this resolution.

**A8.2 — What intersections and overlaps are acceptable?**
Folded paper necessarily overlaps in projection and can place surfaces close
together. Does “nothing intersects visibly wrongly” require physical collision
handling, or simply a controlled fold sequence that avoids obvious penetration?
Also, is resetting after fewer folds acceptable if that preserves readability?

## A9 — Waterfall Release-Time Streaks

**A9.1 — Is a procedural fall renderer acceptable as the trial?**
Our existing Waterfall simulates particles; it does not currently paint noise
per voxel. Sampling noise at release time is therefore a separate rendering
approach, not a direct one-line adjustment to that particle simulation. Should
the trial replace only the fall's visual construction while reusing compatible
floor-splash physics, or are you expecting every existing droplet control to
retain its current meaning?

**A9.2 — Which parts of the accepted four-face look must remain?**
Should the first trial preserve the four-face framing, Ocean palette and
source footprint so the only obvious difference is streak stretching? Or is
a more continuous, full-width curtain the intended result? I recommend the
former for a useful side-by-side comparison with the accepted card.

## A10 — Saturation-Limit Blend

**A10.1 — What quantity is limited?**
Does “sum” mean maximum RGB channel, total R+G+B, luminance, or something else?
Should the blend preserve the ratio of the combined contributions before
channel clipping? Please give the intended formula or a few input/output
examples; those definitions differ in hue and brightness.

**A10.2 — Is neutral overlap legitimate, or should source identity win?**
Uniformly scaling a balanced RGB mixture still produces neutral light. Should
balanced/complementary contributions be allowed to make white/gray, while
avoiding clipping-induced whitening, or should overlaps stay recognizably
colored even when that changes the physical mixture? We already have
strongest-whole-hue selection in some geometry, which solves a different
problem from color mixing. Please identify which result this new trial targets.

## A11 — Anamorphic Text

**A11.1 — May the scattered phase move points off their viewing rays?**
Points sliding only along a ray through the intended text pixel stay aligned
with that pixel from the chosen eye. That alone cannot make scattered text
converge into readability. Is an arbitrary off-ray cloud that interpolates to
the reading positions intended, followed by depth motion along the rays during
the readable hold? I recommend this interpretation of scatter → converge.

**A11.2 — Is five-letter readability a goal or the first prototype's gate?**
May we first prove the perspective effect with a short word/large glyphs,
then establish the usable word length, font and viewing tolerance on each
canvas? The current font and discrete projection may not make five letters
readable at the specified distance, especially on 10-wide faces. Please state
which elements may change before calling the idea unsuccessful.

## A12 — Emblem Faces

**A12.1 — What exactly rotates?**
Is an image supposed to wrap/scroll across four fixed side faces with coherent
seams, or do four image-bearing planes physically rotate through the cube?
The latter leaves the physical faces between quarter-turns. Must the emblem
stay upright/readable on every side, and should back views be corrected rather
than mirrored? I recommend coherent four-face wrapping first, using an original
Cubina placeholder mark unless the owner supplies an emblem.

## After the answers

The animation session and owner will review choices in small sets, record
the agreed version in the cheat sheet, and then build the selected batch.
No production or audio code was changed by preparing these questions.
