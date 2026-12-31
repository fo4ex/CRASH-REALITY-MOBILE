# Procedural mesh deformation prototype

`UCRMeshDeformationComponent` builds a runtime procedural mesh section from supplied panel/part geometry and supports cumulative localized dents and directional bends.

## Blueprint workflow
1. Add the component to a part actor.
2. Supply part-local vertex positions, triangle indices, optional normals, and UV0 to `BuildDeformableSection`.
3. On impact, call `ApplyDent` for a local indentation or `ApplyBend` with a world-space bend direction for a slender mechanical part.
4. Call `ResetDeformation` when the part is repaired.

Repeated deformations now accumulate in a separate per-vertex offset array. A later collision no longer overwrites earlier damage merely because its radius overlaps the same vertices.

## Mechanical part routing

Use `UCRMechanicalDamageVisualComponent` to define independent zones for wheels, rims, suspension arms and steering links. Each zone points to its own `UCRMeshDeformationComponent` target and can receive collision callbacks through an assigned hit-proxy component. See `Docs/MECHANICAL-PARTS-VISUAL-DEFORMATION.md`.

## Current limitations

The component does not automatically extract geometry from an arbitrary Static Mesh asset. It is a visual deformation layer, not a soft-body or finite-element solver. It does not update Chaos collision geometry or mechanically bend suspension constraints. Input normals are retained rather than recalculated after deformation, so strong dents/bends may show shading artifacts. Material assignment, source-mesh visibility and mobile performance must be handled and validated in the Unreal project.
