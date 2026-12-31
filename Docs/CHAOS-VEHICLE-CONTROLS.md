# Chaos vehicle control bridge

## Purpose

`UCRVehicleControlComponent` forwards normalized throttle, brake, steering, handbrake and target-gear inputs to Unreal Engine's `UChaosWheeledVehicleMovementComponent`. It can read `UCRVehicleHandlingDamageComponent` and apply optional input modifiers using accumulated damage.

## Setup

1. Add a Chaos wheeled vehicle movement component to the vehicle actor.
2. Add `CRVehicleHandlingDamageComponent` and `CRVehicleControlComponent` to that same actor.
3. Configure the handling component's wheel indices and per-wheel baseline values as described in `WHEEL-SUSPENSION-STEERING-DAMAGE.md`.
4. Call the control component's input functions from Enhanced Input or a touch-control Blueprint.
5. The optional input-side damage modifiers are disabled by default to avoid stacking them on top of direct per-wheel Chaos damage. Enable `bApplyHandlingDamageToInputs` only when you deliberately want the extra gameplay penalty, then tune its three influence properties.

## Damage response

- Average tire health can reduce requested throttle by up to `TireDamageThrottleInfluence`.
- Average front steering health can reduce steering input by up to `SteeringDamageInfluence`.
- Average front suspension health can further reduce steering input using `SuspensionDamageSteeringInfluence`.
- The handling damage component separately modifies per-wheel Chaos friction, maximum steer angle and configured suspension parameters.
- Brake, handbrake and gear inputs are passed through unchanged.

## Scope and limitations

Input modifiers are gameplay assists, while per-wheel friction and suspension setters update the Chaos simulation. Neither layer models tire temperature, pressure, tread wear, nonlinear tire curves, bent suspension geometry or steering-rack damage. The existing powertrain prototype remains separate from Chaos. Project compilation and in-engine handling calibration are still required.
