# Mechanical Parts Visual Deformation

## Purpose

`UCRMechanicalDamageVisualComponent` routes impact damage to separately authored deformation targets for wheels, rims, suspension arms and steering links. Wheel/rim zones use localized dents; suspension arms and steering links use directional bends. Each zone has independent damage accumulation and repair.

## Preparing a deformable part

1. Create a separate actor or child actor for each deformable visual part (for example, a left front suspension arm).
2. Add `UCRMeshDeformationComponent` to that part actor.
3. Prepare the part's vertices, triangle indices, normals and UV0 in that actor's local coordinate space.
4. Call `BuildDeformableSection` during initialization to create its runtime procedural mesh.
5. Assign the prepared `UCRMeshDeformationComponent` to one matching zone in the vehicle's `UCRMechanicalDamageVisualComponent`.

The deformation component does not automatically extract topology from an arbitrary Static Mesh asset. The prepared procedural section is the visible deformable geometry; the authored source mesh should be hidden or otherwise managed by the vehicle Blueprint to avoid overlapping surfaces.

## Configure zones

Add entries with unique IDs such as `FrontLeftTire`, `FrontLeftRim`, `FrontLeftLowerArm` and `FrontLeftTieRod`.

- Use `Dent` for tire/rim/panel-like local indentation.
- Use `Bend` for slender suspension arms, tie rods and steering links.
- Assign a unique deformation target to each independently repairable zone.
- Optionally assign a collision primitive as `HitProxy` to receive collision callbacks.
- Tune impulse threshold, influence radius and maximum deformation values for the scale of the authored mesh.

Collision-driven damage uses the magnitude of Unreal's reported normal impulse as a configurable damage dose. For gameplay systems with a better calibrated impact estimate, call `ApplyMechanicalDamage` directly and provide a normalized 0..1 damage dose, world impact point and world deformation direction.

## Runtime API

- `ApplyMechanicalDamage` accumulates a localized dent or directional bend on the selected zone.
- `GetZoneDamage` returns the zone's accumulated normalized damage.
- `RepairZone` resets one target mesh and its damage state.
- `RepairAllZones` resets all configured targets.
- `OnMechanicalZoneDamaged` reports zone ID, current damage, impact location and deformation direction.

The underlying `UCRMeshDeformationComponent` now accumulates vertex offsets across repeated impacts, instead of recalculating every impact from the original vertices and overwriting earlier dents. Reset clears the accumulated offsets.

## Limitations

This is a visual procedural-mesh prototype, not a finite-element or soft-body vehicle solver. It does not change Chaos collision geometry, bend physical suspension constraints, deform the tire's physical collision shape, split combined meshes, or automatically produce torn rubber/metal fragments. Normals are retained from the input mesh and may need recalculation for strong bends. Each deformable mesh requires prepared geometry, suitable material assignment and runtime profiling. The C++ has not been compiled or tested in Unreal Engine 5.4 in this environment.
