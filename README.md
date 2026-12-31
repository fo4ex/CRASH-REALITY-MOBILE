# CRASH REALITY MOBILE

Android vehicle-crash simulation prototype for Unreal Engine 5.4.

## Current development

The repository includes an Unreal Engine 5.4 project skeleton, a runtime greybox course actor that generates six collision-enabled blockout layouts with one sample destructible prop per layout, an impact-damage component that estimates collision energy and emits Blueprint events, a panel-local damage tracker that accumulates tagged body-zone damage, and an experimental procedural-mesh dent component driven by supplied panel geometry, a standalone engine/gearbox torque model, a Blueprint-facing input bridge for Chaos wheeled vehicles, and a per-corner wheel/tire/suspension/steering damage-state component. The handling damage component emits Blueprint events and now updates per-wheel Chaos friction, front-wheel steering angle, and configured suspension rate/damping/preload from damage health. The Chaos input bridge also retains optional throttle/steering reductions. The suspension response remains a parameter-level approximation; it does not bend suspension geometry or simulate broken links. The powertrain model is not yet connected to Chaos wheel physics. See `Docs/RUNTIME-COURSE-BLOCKOUT.md`, `Docs/IMPACT-DAMAGE-PIPELINE.md`, `Docs/POWERTRAIN-PROTOTYPE.md`, `Docs/CHAOS-VEHICLE-CONTROLS.md`, and `Docs/WHEEL-SUSPENSION-STEERING-DAMAGE.md` for usage and limitations.

## Important status

This is an uncompiled development kit, not a finished game or APK. The structural damage solver is an experimental node/beam prototype; it is not BeamNG-grade soft-body physics. The six maps are specifications, not ready-to-play Unreal `.umap` levels. Build and validate in Unreal Engine 5.4 before treating any feature as production-ready.


## Body damage prototypes

The project now contains experimental panel-local damage tracking, a cumulative procedural-mesh dent/bend system with separate wheel/rim/suspension/steering-link visual zones, detachable/breakable part states with runtime physics constraints and transform-restoring repair, and per-window crack/shatter states with pre-authored physics-driven shard components, timed cleanup, repair restoration, and optional Niagara/audio effects. A configurable impact-effects component now supports dust, sparks, smoke, sound, impact decals, radial environment impulses and Blueprint-fed tire-mark segments. A separate environment-destruction component adds per-prop health, break states, pre-authored physics debris, effects and repair, and is integrated into all six greybox course layouts. These systems expect separately authored collision components, glass shard components and/or supplied panel geometry; they do not yet provide automatic mesh splitting or a complete soft-body solver. See `Docs/PANEL-DAMAGE-TRACKING.md`, `Docs/MESH-DEFORMATION-PROTOTYPE.md`, `Docs/MECHANICAL-PARTS-VISUAL-DEFORMATION.md`, `Docs/DETACHABLE-VEHICLE-PARTS.md`, `Docs/GLASS-DAMAGE-PROTOTYPE.md`, `Docs/IMPACT-EFFECTS-AND-TIRE-MARKS.md`, and `Docs/ENVIRONMENT-DESTRUCTION.md`.
