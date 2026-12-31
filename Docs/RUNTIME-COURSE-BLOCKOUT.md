# Runtime crash-course blockout

```cpp
// In a level Blueprint or another actor:
ACRTestCourseActor* Course = GetWorld()->SpawnActor<ACRTestCourseActor>();
Course->Layout = ECRCourseLayout::ConstructionSite;
Course->CourseScale = 1.0f;
Course->RerunConstructionScripts();
```

The actor creates collision-enabled greybox geometry using Unreal's built-in cube mesh. It is intended to give the project an actual runtime/editor blockout instead of map descriptions alone.

## Layouts
- Laboratory: offset barriers and a rigid impact block.
- Construction site: stacked concrete blocks and a beam obstacle.
- Industrial yard: repeated pallet-like obstacles and a loading dock.
- Mountain pass: narrow corridor and roadblock.
- Desert proving ground: repeated test humps and an impact wall.
- Urban district: blockout buildings and a central divider.

## Current limitations
This is greybox geometry, not finished environment art. Obstacles are static and do not simulate fracture or structural collapse. The blockout does not create a drivable vehicle, traffic, AI, checkpoints, a UI, or a complete Unreal map asset. It has not yet been compiled against the target Unreal version; validate in an Unreal 5.4 project before relying on it. The actor expects the Engine basic cube asset to be available.

## Suggested validation
1. Add the actor class to an Unreal level.
2. Change Layout through all six enum values and confirm geometry regenerates.
3. Verify collision using a test pawn.
4. Check actor construction repeatedly for duplicate components or editor warnings.
5. Profile collision and draw cost on the target Android device before adding detail.
