# Detachable vehicle part prototype

UCRVehiclePartComponent tracks named components as Attached, Detached, or Broken.

## Setup
1. Add the component to the vehicle actor.
2. Add slots for parts such as FrontBumper, RearBumper, Hood, DoorLeft, or MirrorLeft.
3. Assign each slot's separate primitive component and tune detach/break impulse thresholds.
4. Ensure the assigned primitive has collision and physics simulation support.
5. Bind OnPartStateChanged to update HUD or effects.

Collision impulses can trigger detach or break transitions. Detach keeps the part's world transform, enables physics, and applies the impact impulse. Repair reattaches the component to the vehicle root and resets its state.

## Limits
This prototype assumes each detachable part is already a separate component. It does not split a combined mesh, model glass shards, create fracture geometry, or implement constraints/hinges for doors. Repair restores attachment to the actor root, not a bespoke authored socket transform. Validate collision behavior, ownership, and physics settings in Unreal Engine 5.4 before production use.
