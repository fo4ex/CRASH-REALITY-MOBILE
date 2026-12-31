# Procedural mesh dent prototype

UCRMeshDeformationComponent provides a runtime geometry-deformation path using a procedural mesh section.

## Blueprint workflow
1. Add the component to an actor.
2. Supply panel-local vertex positions, triangle indices, optional normals, and UV0 to BuildDeformableSection.
3. On collision, pass the world-space impact point, dent radius, and positive depth to ApplyDent.
4. Call ResetDeformation when the panel is repaired.

Input mesh data must be prepared by the project, for example as panel-specific arrays. The component does not automatically extract geometry from an arbitrary Static Mesh asset.

## Current limitations
This is a localized radial dent prototype, not a soft-body solver. It keeps supplied normals and does not recompute collision topology, stress propagation, panel seams, or structural failure. Repeated dents are calculated from original vertex positions, so a later call can overwrite earlier deformation in its radius. API compatibility and performance require an Unreal Engine 5.4 build and device profiling.
