# CRASH REALITY MOBILE

Android vehicle-crash simulation prototype for Unreal Engine 5.4.

## Current development

The repository includes an Unreal Engine 5.4 project skeleton, a runtime greybox course actor that generates six collision-enabled blockout layouts, an impact-damage component that estimates collision energy and emits Blueprint events, and a standalone engine/gearbox torque model. The powertrain model is not yet connected to Chaos wheel physics. See `Docs/RUNTIME-COURSE-BLOCKOUT.md` and `Docs/IMPACT-DAMAGE-PIPELINE.md` for usage and limitations.


## Important status

This is an uncompiled development kit, not a finished game or APK. The structural damage solver is an experimental node/beam prototype; it is not BeamNG-grade soft-body physics. The six maps are specifications, not ready-to-play Unreal `.umap` levels. Build and validate in Unreal Engine 5.4 before treating any feature as production-ready.
