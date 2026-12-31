# CRASH REALITY MOBILE

Android vehicle-crash simulation prototype for Unreal Engine 5.4.

## Current development

The repository now includes a runtime greybox course actor at `Source/CrashReality/Maps/CRTestCourseActor.*`. It can generate six collision-enabled blockout layouts from Unreal's built-in cube mesh. See `Docs/RUNTIME-COURSE-BLOCKOUT.md` for usage and validation notes.


## Important status

This is an uncompiled development kit, not a finished game or APK. The structural damage solver is an experimental node/beam prototype; it is not BeamNG-grade soft-body physics. The six maps are specifications, not ready-to-play Unreal `.umap` levels. Build and validate in Unreal Engine 5.4 before treating any feature as production-ready.
