# Wheel, Suspension and Steering Damage Prototype

## Purpose

`UCRVehicleHandlingDamageComponent` tracks damage independently for each configured vehicle corner. Each slot stores tire, suspension and steering health in the 0..1 range and exposes Blueprint events for gameplay, UI, repair and later vehicle-physics integration.

## Setup

1. Add `CRVehicleHandlingDamageComponent` to the vehicle Blueprint.
2. Add four entries to `Corners`, using unique IDs such as `FrontLeft`, `FrontRight`, `RearLeft` and `RearRight`.
3. Assign the matching wheel collision primitive to each entry.
4. Ensure the assigned primitives generate hit events and have collision configured to report blocking impacts.
5. Bind `OnCornerDamage` to the vehicle Blueprint, damage UI or repair system.

The component automatically binds the configured collision primitives at BeginPlay. Blueprints can also call `ApplyImpactToCorner` with an energy estimate supplied by another collision or vehicle system.

## Runtime API

- `ApplyImpactToCorner(CornerId, ImpactEnergyJoules)` applies an energy-based damage estimate to the selected corner.
- `GetCornerDamage` returns normalized tire, suspension and steering damage.
- `ResetCorner` repairs one corner's tracked condition.
- `ResetAllCorners` repairs all tracked corners.
- `OnCornerDamage` reports the corner ID, three normalized damage values and the impact energy.

The energy thresholds are exposed for tuning. They are prototype gameplay parameters and require calibration against the vehicle mass, collision setup and desired damage curve.

## Current limitations

This is a damage-state and Blueprint-event layer, not a complete mechanical simulation. It does not yet bend suspension links, change wheel alignment, puncture a tire mesh, simulate a broken steering rack, or directly alter Chaos wheel friction, suspension travel or steering input. Connect the exposed damage values to the vehicle movement Blueprint to implement those effects. The automatic hit estimate uses the configured wheel primitive's mass and relative contact-point velocity; for non-simulating or custom vehicle setups, call `ApplyImpactToCorner` from a better-calibrated impact source.

The source has not been compiled or tested in Unreal Engine in this environment.
