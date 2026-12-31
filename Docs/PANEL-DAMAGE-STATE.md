# Per-panel vehicle damage state

`UCRPanelDamageComponent` stores independent normalized damage values (0–1)
for front/rear bumpers, hood, trunk, doors, fenders, rear quarters, roof and
windshield. Blueprint can apply damage, query values, repair one panel or repair
the entire vehicle. The `OnPanelDamageChanged` event is broadcast only when a
value changes.

## Connecting collision detection
Use the impact component's collision event in the vehicle Blueprint, determine
the affected panel from the hit component or hit location, then call
`ApplyPanelDamage` with a tuned damage increment. Keep panel mapping and damage
thresholds specific to the vehicle mesh.

## Visual and physical limitations
This component only tracks damage state. It does not bend geometry, break glass,
detach parts, or change suspension/steering. Those require separate mesh
deformation, fracture and vehicle-physics systems. Values are runtime state and
are not yet serialized to save games. The code has not been compiled against
Unreal Engine 5.4 in this environment.
