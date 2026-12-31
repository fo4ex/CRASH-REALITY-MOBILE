# Impact damage event pipeline

`UCRImpactDamageComponent` binds hit callbacks on primitive components owned by its actor. It estimates impact kinetic energy from the hit component's mass and contact-point velocity, applies a configurable threshold, accumulates a normalized damage signal, and broadcasts `OnImpactDamage`.

## Blueprint integration
1. Add `CRImpactDamageComponent` to the vehicle actor.
2. Ensure the relevant body/bumper collision components generate hit events and have collision enabled.
3. Bind to `OnImpactDamage` in the vehicle Blueprint.
4. Route the event to per-panel damage state and telemetry; do not treat this aggregate signal as mesh deformation.

## Important physics caveats
- The estimate uses the hit component's mass and velocity, not a full two-body effective-mass solution.
- It does not yet distinguish front, side, rear, roof, or individual body panels.
- It does not deform render meshes, alter suspension, break glass, detach parts, or persist damage.
- Physics hit events depend on component collision and hit-event settings.
- This is a gameplay damage signal, not a validated crash-energy measurement.

## Manual test matrix
| Test | Expected result |
|---|---|
| No collision | No damage event |
| Contact below configured speed threshold | Ignored |
| Higher-speed collision | Event with higher estimated energy |
| Repeated collisions | Accumulated damage rises toward 1 |
| Component without physics simulation | May report no useful velocity; verify in target vehicle setup |
| Android packaged build | Confirm callback frequency and CPU cost on device |

Tune thresholds only after instrumented tests with known vehicle mass and speed.