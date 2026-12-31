# Detachable vehicle parts and physics constraints

`UCRVehiclePartComponent` tracks named parts as `Attached`, `Detached` or `Broken` and supports runtime physical constraints between a part and the vehicle body.

## Setup

1. Add `UCRVehiclePartComponent` to the vehicle actor.
2. Create each detachable part as its own movable `UPrimitiveComponent` with a collision shape.
3. Add a slot for the part and assign `PartComponent`.
4. Assign `ParentBody` to the simulating rigid body that carries the part. If omitted, the component tries the part's original attach parent and then the vehicle root, preferring a body that is already simulating physics.
5. Set the linear and angular constraint break thresholds. These are force and torque thresholds, not the hit-impulse thresholds.
6. Keep `bUseHingeConstraint` disabled for rigid parts. Enable it for a door-like part and tune `HingeLimitDegrees`.
7. Tune `DetachImpulseThreshold` and `BreakImpulseThreshold` for hit-event gameplay transitions.
8. Bind `OnPartStateChanged` to the HUD, effects and repair UI.

At BeginPlay, the component stores the authored parent and relative transform, makes the part a simulated body, and creates a `UPhysicsConstraintComponent`. The default joint locks translation and rotation. A hinge preset locks translation and swing while allowing limited twist. Linear and angular break thresholds allow Chaos to break the joint under simulated force/torque.

## Runtime behavior

- A hit above the detach impulse threshold breaks the constraint and releases the part with the impact impulse.
- A hit above the higher break threshold releases the constraint, hides the part and disables its collision.
- A constraint that breaks from physical force is detected during component tick and changes the state to `Detached`.
- `RepairPart` restores the saved parent and relative transform, then attempts to recreate the joint.
- `RepairAllParts` repairs every configured slot.
- `GetPartState` returns the tracked state for a part ID.

## Important setup notes

Both the parent body and detachable part need valid physics bodies. The parent body must already be simulating physics for the runtime constraint to be created. If it is not, the part remains attached as a non-simulating fallback and cannot be constraint-released until the vehicle Blueprint provides a valid simulating parent body. For a Chaos vehicle, assign the vehicle's physics-simulating chassis body explicitly when the root is not the correct primitive.

The hinge preset is intended for simple door-like motion. Suspension systems need multiple authored links and joints with deliberately chosen axes and limits; a single hinge is not a full suspension rig. Configure wheel hubs, control arms, tie rods and dampers as separate parts with their own constraints for more detailed results.

## Limitations

The component does not split combined meshes, generate fracture shards, or repair bent geometry automatically. The `Broken` state hides the configured part rather than generating fragments. Runtime constraint creation, collision filtering, threshold tuning and repair transforms must be compiled and tested with the actual vehicle in Unreal Engine 5.4. This repository has not yet been compiled in that environment.
