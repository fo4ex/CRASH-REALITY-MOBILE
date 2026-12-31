# Wheel, Suspension and Steering Damage Prototype

## Purpose

`UCRVehicleHandlingDamageComponent` tracks damage independently for each configured vehicle corner and now applies damage directly to the matching Chaos wheel at runtime: tire damage reduces that wheel's friction multiplier, steering damage reduces its maximum steering angle, and optional suspension damage reduces spring rate, damping and preload.

## Setup

1. Add a Chaos wheeled vehicle movement component and `CRVehicleHandlingDamageComponent` to the same vehicle actor.
2. Add four entries to `Corners`, using unique IDs such as `FrontLeft`, `FrontRight`, `RearLeft` and `RearRight`.
3. Set `ChaosWheelIndex` to the matching index in the vehicle's Wheel Setups array. Keep the same order used by the Chaos movement component.
4. Set `bSteeringAxle` to true on the two front wheel entries.
5. Copy each wheel's normal friction multiplier into `BaseFrictionMultiplier`; the default neutral multiplier is 1.0.
6. Copy the front wheels' normal maximum steering angles into `BaseMaxSteerAngleDegrees`.
7. To enable suspension damage for a corner, turn on `bApplySuspensionDamageToChaos` and enter that wheel's normal suspension rate, damping, preload, max raise and max drop. These baseline values are vehicle-specific; do not rely on the sample defaults.
8. Optionally assign a collision primitive to `WheelCollision` for hit-event-based damage. Blueprints can also call `ApplyImpactToCorner` from a trusted impact calculation.
9. Tune the minimum friction, spring, damping and steering scales on the component.

## Runtime effects

- Tire health scales the Chaos wheel friction multiplier, reducing the per-wheel tire force limit.
- Front steering health scales the affected wheel's maximum steering angle.
- When enabled and configured, suspension health scales spring rate, damping and preload through Chaos suspension parameters.
- Repair restores the values from the configured per-wheel baselines.
- The existing control component still applies optional throttle/steering input modifiers as an additional gameplay layer.

## Runtime API

- `ApplyImpactToCorner(CornerId, ImpactEnergyJoules)` applies damage and updates the associated Chaos wheel.
- `GetCornerDamage` returns normalized tire, suspension and steering damage.
- `GetAverageTireHealth01` returns average tire health across configured corners.
- `GetAverageSuspensionHealth01` and `GetAverageSteeringHealth01` return front-axle averages.
- `ResetCorner` and `ResetAllCorners` restore damage health and configured Chaos wheel baselines.
- `OnCornerDamage` reports the corner ID, three normalized damage values and impact energy.

## Limitations

This uses Chaos runtime wheel-friction, maximum-steering-angle and suspension-parameter setters. It remains an uncompiled development prototype requiring an Unreal Engine 5.4 build, runtime testing and tuning; it is not a validated tire or suspension engineering model. It does not physically tear tire meshes, bend control arms, change suspension hardpoints, or simulate a broken steering rack. A fully detached or collapsed suspension requires additional geometry, constraints and failure-state handling. Collision energy estimation remains approximate. The code has not yet been compiled or run in Unreal Engine 5.4 in this environment.
