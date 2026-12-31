# Chaos vehicle control bridge

## Purpose

`UCRVehicleControlComponent` forwards normalized throttle, brake, steering, handbrake and target-gear inputs to Unreal Engine's `UChaosWheeledVehicleMovementComponent`. It can also read `UCRVehicleHandlingDamageComponent` and scale throttle/steering input using accumulated wheel damage.

## Setup

1. Add a Chaos wheeled vehicle movement component to the vehicle actor.
2. Add `CRVehicleHandlingDamageComponent` and `CRVehicleControlComponent` to that same actor.
3. Configure one handling-damage slot for each wheel corner and assign its collision primitive.
4. Enable `bSteeringAxle` on the two front-corner slots so steering and front suspension health use the front axle average.
5. Call the control component's input functions from Enhanced Input or a touch-control Blueprint.
6. Tune the three damage-influence properties on the control component. Set `bApplyHandlingDamageToInputs` to false to bypass the modifiers.

## Damage response currently implemented

- Average tire health scales requested throttle by up to `TireDamageThrottleInfluence`.
- Average front steering health scales steering input by up to `SteeringDamageInfluence`.
- Average front suspension health adds a second steering-input reduction using `SuspensionDamageSteeringInfluence`.
- Brake, handbrake and gear inputs are passed through unchanged.

The modifiers are queried when input is sent, so repairs take effect on the next control update without a separate refresh call.

## Scope and limitations

These are controllable gameplay approximations. They reduce requested input; they do not yet modify Chaos tire friction, wheel slip, suspension travel, wheel alignment, steering-rack geometry or individual wheel torque. For physically correct tire grip loss and suspension failure, the next integration must configure the Chaos wheel/tire simulation or a custom vehicle-physics layer. The existing powertrain prototype also remains separate from Chaos.

The project has not been compiled against an installed Unreal Engine 5.4 toolchain in this environment. API compatibility and runtime handling must be verified in an actual UE build.
