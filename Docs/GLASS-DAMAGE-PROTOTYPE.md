# Glass damage and physical shard prototype

`UCRGlassDamageComponent` provides per-window `Intact`, `Cracked` and `Shattered` states. Shattered windows can now release pre-authored shard components as independent physics bodies, play optional Niagara/audio effects and restore their original shard layout when repaired.

## Setup

1. Create a separate collision primitive for each intact glass panel.
2. Prepare separate shard mesh components for that window. Each shard must be its own movable primitive component with a valid simple collision body. The component enables physics simulation when the glass breaks.
3. Add `CRGlassDamageComponent` to the vehicle actor.
4. Add a `GlassPanels` entry with a unique `GlassId` and assign the intact `GlassComponent`.
5. Add all pre-authored shard components to that panel's `Shards` array. At BeginPlay the component remembers each shard's parent, relative transform and world transform, then hides it and disables collision.
6. Set crack and shatter impulse thresholds. Tune `ShardImpulseScale`, `RadialShardImpulse`, `ShardAngularImpulse` and `ShardLifetimeSeconds` for the vehicle scale and mobile performance.
7. Optionally assign a Niagara `ShatterEffect` and `ShatterSound`.
8. Bind `OnGlassStateChanged` and `OnGlassShattered` to the HUD, camera feedback and any additional effects.

## Runtime behavior

- A hit above the crack threshold changes the panel to `Cracked`.
- A hit above the shatter threshold hides the intact glass, disables its collision and releases configured shards.
- Each shard detaches, enables collision and physics simulation, and receives an outward impulse plus randomized linear/angular impulse.
- The optional Niagara system and sound play at the impact location.
- Shards are hidden and deactivated after `ShardLifetimeSeconds` when the value is greater than zero. Set it to zero to keep shards until repair or level cleanup.
- `ShatterGlass` can be called by another damage system with a custom impact point, impulse and normal.
- `RepairGlass` restores the shard components to their original parents and relative transforms, cancels pending cleanup and restores the intact glass.
- `RepairAllGlass` repairs every configured panel.

## Events

- `OnGlassStateChanged` reports the glass ID and the new state.
- `OnGlassShattered` reports the glass ID, impact point, impact impulse and the number of released shard components. Use it for additional camera or gameplay feedback.

## Important limitations

The system does not automatically cut an arbitrary glass Static Mesh into fragments. Shard geometry must be authored as separate components and assigned per panel. The component provides fragment rigid-body motion and configurable effects; it does not simulate realistic laminated-glass cracking, microscopic fracture propagation, or aerodynamic shard behavior. Physics collision complexity and shard count must be kept low and profiled for Android. Niagara and sound assets are optional and must be assigned in the vehicle Blueprint. The code has not been compiled or tested in Unreal Engine 5.4 in this environment.
