# Chaos vehicle control bridge

## Purpose
`UCRVehicleControlComponent` is a small Blueprint-facing bridge to Unreal Engine's
`UChaosWheeledVehicleMovementComponent`. It forwards normalized throttle, brake,
steering, handbrake and target-gear inputs. Steering uses a configurable dead zone.

## Setup
1. Add a Chaos wheeled vehicle movement component to the vehicle actor.
2. Add `CRVehicleControlComponent` to that same actor.
3. Call its input functions from Enhanced Input or a touch-control Blueprint.
4. Set the movement component's wheel setups, engine, transmission, differential,
   suspension and tire configuration separately.

## Scope and limitations
This is an input adapter, not a complete vehicle simulation. It does not configure
wheel physics, create a vehicle mesh, implement soft-body deformation, or connect
the existing powertrain prototype to Chaos. The project has not yet been compiled
against an installed Unreal Engine 5.4 toolchain; API compatibility must be verified
in an actual UE build.
