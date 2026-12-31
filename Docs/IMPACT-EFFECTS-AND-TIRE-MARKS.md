# Impact effects, environment reaction and tire marks

`UCRImpactEffectsComponent` listens to collision events from configured vehicle primitives and produces optional Niagara effects, sound, impact decals, radial impulses on nearby physics bodies, and continuous tire-mark decal segments.

## Setup

1. Add `CRImpactEffectsComponent` to the vehicle actor.
2. Leave `ImpactSources` empty to bind all primitive components on the owner, or explicitly assign only the body/wheel components that should generate effects.
3. Assign optional Niagara systems to `DustEffect`, `SparkEffect` and `HeavySmokeEffect`.
4. Assign an optional `ImpactSound`.
5. Assign a decal material to `ImpactDecalMaterial` for impact marks and tune its size/lifetime.
6. Assign a tire-mark decal material to `TireMarkMaterial`.
7. Tune impulse thresholds, cooldown and decal lifetimes for the vehicle scale and Android performance.
8. Bind `OnImpactFeedback` for extra camera shake, UI feedback or game logic.

## Collision feedback

- Impacts above `MinimumEffectImpulse` spawn the configured dust effect.
- Impacts above `SparkImpulseThreshold` may also spawn sparks.
- Impacts above `HeavyImpactImpulseThreshold` may also spawn heavy smoke.
- The sound volume scales with impulse magnitude.
- An optional impact decal is projected along the collision normal.
- A per-component cooldown prevents repeated hit callbacks from spamming effects.

Niagara systems and sound/decal assets are optional; the project does not include finished art assets for them yet.

## Tire marks

Call `AddTireMarkPoint(WheelId, WorldPosition, SurfaceNormal, WidthCm)` from the vehicle's wheel/surface contact update while the tire is slipping or braking. The first call stores the starting point; subsequent calls create a decal segment after the minimum segment distance is reached. Use a separate ID for each wheel. Call `ClearTireTrack` to reset one wheel's continuity or `ClearAllTireTracks` to reset all stored points.

This component provides the mark-generation API but does not yet detect tire slip automatically or determine wheel-ground contact points. The vehicle Blueprint or a future wheel-contact component must supply those data.

## Environment reaction

For high-energy impacts, the component overlaps nearby objects on the PhysicsBody object channel and applies one mass-aware radial impulse per affected actor. Nearby objects must have a simulating primitive body and be configured to respond to physics impulses. This is a simple gameplay reaction, not a full destruction/fracture system.

## Events

`OnImpactFeedback` reports the hit primitive, impulse magnitude, world impact point and surface normal. Use it for camera shake, additional effects or telemetry.

## Limitations

The implementation has not been compiled or profiled in Unreal Engine 5.4. Effects require authored Niagara/sound/material assets. Tire marks require external wheel slip/contact data, and debris reaction requires physically simulated environment objects. Decal overdraw, overlap queries and Niagara counts must be profiled on the target Android device.
