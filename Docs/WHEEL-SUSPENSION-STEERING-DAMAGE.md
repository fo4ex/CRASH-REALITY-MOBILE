# Wheel, Suspension and Steering Damage Prototype

## Purpose

`UCRVehicleHandlingDamageComponent` tracks damage independently for each configured vehicle corner. Each slot stores tire, suspension and steering health in the 0..1 range and emits Blueprint events. It also exposes average health values consumed by the Chaos control bridge.

## Setup

1. Add `CRVehicleHandlingDamageComponent` to the vehicle Blueprint.
2. Add four entries to `Corners`, using unique IDs such as `FrontLeft`, `FrontRight`, `RearLeft` and `RearRight`.
3. Assign the matching wheel collision primitive to each entry.
4. Set `bSteeringAxle` to true on the two front wheel entries; leave it false on rear entries.
5. Ensure assigned primitives generate hit events and have collision configured to report blocking impacts.
6. Add `CRVehicleControlComponent` to the same actor. It discovers the damage component automatically and applies configurable throttle/steering modifiers.

## Runtime API

- `ApplyImpactToCorner(CornerId, ImpactEnergyJoules)` applies an energy-based damage estimate to the selected corner.
- `GetCornerDamage` returns normalized tire, suspension and steering damage.
- `GetAverageTireHealth01` returns average tire health across configured corners.
- `GetAverageSuspensionHealth01` and `GetAverageSteeringHealth01` return front-axle averages.
- `ResetCorner` repairs one corner's tracked condition.
- `ResetAllCorners` repairs all tracked corners.
- `OnCornerDamage` reports the corner ID, three normalized damage values and impact energy.

## Current limitations

The handling state is not a complete mechanical simulation. The control bridge currently scales requested throttle and steering inputs as an arcade-style response; it does not directly alter Chaos tire friction, wheel slip, suspension travel, wheel alignment, steering-rack geometry or individual wheel torque. The automatic hit estimate uses the wheel primitive's mass and relative contact-point velocity, so it is a coarse proxy and requires calibration. The source has not been compiled or tested in Unreal Engine in this environment.
