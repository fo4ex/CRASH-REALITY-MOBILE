# Panel-local damage tracking

`UCRPanelDamageComponent` stores normalized damage (0..1) for named vehicle panels and reports collision updates to Blueprint.

## Setup
1. Add the component to the vehicle actor.
2. Add zone entries with IDs such as `FrontBumper`, `Hood`, or `FrontLeftDoor`.
3. Add a matching component tag to each collision primitive: `CRZone_FrontBumper`, `CRZone_Hood`, etc.
4. Ensure the primitive has collision enabled and generates hit events.
5. Bind `OnPanelDamageChanged` in Blueprint to update materials, swap damaged meshes, or trigger later deformation logic.

`FullDamageImpulse` is a tuning threshold, not a calibrated material property. Damage accumulates from the hit event's normal impulse and is clamped to 1.0.

## Limits
This component tracks per-panel damage and emits impact location data. It does not deform vertices, create dents, break glass, detach parts, or calculate structural stress. It is an integration layer for later systems. It has not been compiled against Unreal Engine in this environment.
