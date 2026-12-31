# Environment destruction prototype

`UCREnvironmentDestructionComponent` adds damageable environment props with health, damage states, pre-authored physics fragments, optional break effects and repair. It is intended for standalone prop actors or environment actors whose breakable pieces are configured in a Blueprint. The runtime greybox course actor also demonstrates it with one sample breakable prop in each of its six layouts.

## Setup

1. Create a separate actor for a breakable prop such as a road sign, fence section, crate, barrier segment or construction object.
2. Add `UCREnvironmentDestructionComponent` to that actor.
3. Add a `Targets` entry with a unique ID and assign its intact `MainComponent`.
4. Create each breakable fragment as its own movable primitive component with a valid simple collision body and add it to the target's `Fragments` array.
5. Tune `MaximumHealth` and `ImpulseForFullDamage`. A hit at the full-damage impulse removes approximately all remaining health; smaller hits accumulate.
6. Tune the fragment impulse and lifetime values for the target's size and Android performance.
7. Optionally assign a Niagara `BreakEffect` and `BreakSound`.
8. Bind `OnTargetChanged` to score, HUD, mission logic or additional effects.

The component initializes intact targets at their configured maximum health, remembers the parent and original transforms of every fragment at BeginPlay, then hides those fragments and disables their collision until the prop is destroyed. It enables hit notifications on each main prop component. If a swept hit reports zero normal impulse but the contacting component simulates physics, the damage component estimates impact momentum from contact-point velocity and mass.

## Runtime behavior

- Collision hits on the configured main component reduce target health.
- Targets transition from `Intact` to `Damaged` and then `Destroyed`.
- When destroyed, the intact prop is hidden and collision is disabled.
- Configured fragments detach, enable physics/collision, and receive impact-based plus radial/randomized linear and angular impulses.
- Fragments are hidden and deactivated after `FragmentLifetimeSeconds` when the value is greater than zero. Set it to zero to leave them until repair or level cleanup.
- Optional Niagara and sound effects play at the break location.
- `ApplyImpact` allows another collision/damage system to supply a calibrated impact value.
- `DestroyTarget` forces destruction, `GetTargetHealth` and `GetTargetState` expose status, and `RepairTarget` / `RepairAllTargets` restore the original prop and fragment transforms.

## Suggested uses

Use separate target entries/actors for breakable fence panels, street signs, lightweight road barriers, crates, pallet stacks, lamps, construction props and decorative facade elements. Keep heavy structural walls and buildings non-destructible unless they have a deliberately authored fracture plan.

## Limitations

This prototype does not automatically fracture arbitrary Static Mesh assets. Each prop and its debris fragments must be authored as separate primitive components with suitable simple collision. It does not generate Geometry Collection assets, simulate structural crack propagation, or collapse large buildings. The fallback momentum estimate is only a coarse damage proxy, not the actual solver impulse. For custom movement or non-simulating hit sources, call `ApplyImpact` with a calibrated impact magnitude. Collision response, fragment mass, impulse thresholds, and debris counts require Unreal Engine 5.4 runtime testing and mobile profiling. The repository has not been compiled or tested in Unreal Engine 5.4 in this environment.
