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
- Laboratory: offset barriers, a rigid impact block and a breakable crate.
- Construction site: stacked concrete blocks, a beam obstacle and a breakable worksite prop.
- Industrial yard: pallet-like obstacles, a loading dock and a breakable pallet stack.
- Mountain pass: narrow corridor, roadblock and breakable rock prop.
- Desert proving ground: repeated test humps, impact wall and breakable safety barrier.
- Urban district: blockout buildings, central divider and breakable street barrier.

## Destructible test props

The course actor owns a `UCREnvironmentDestructionComponent` and a `UCRStructuralDestructionComponent`, and creates one example small destructible prop for each layout. The structural controller automatically discovers Geometry Collection components added to the course actor or its Blueprint subclass. Each example uses a main collision mesh plus eight pre-authored cube fragments. Impacts reduce health; when health reaches zero, the main mesh is hidden and the fragments detach, receive physics impulses and are cleaned up after their configured lifetime.

These are greybox fracture chunks, not automatically generated geometry fractures. Large building/wall destruction uses Chaos Geometry Collection assets authored separately in Unreal Editor; no such building assets are included yet. See `Docs/STRUCTURAL-CHAOS-DESTRUCTION.md`. The prop setup is a working example of how to configure the reusable destruction component for authored environment assets.

## Current limitations

This is greybox geometry, not finished environment art. Most walls, buildings and obstacles remain static and indestructible; only the named sample props use the new damage system. The breakable chunks are simple cube pieces and do not simulate structural fracture propagation or realistic material failure. The blockout does not create a drivable vehicle, traffic, AI, checkpoints, a UI, or a complete Unreal map asset. It has not yet been compiled against the target Unreal version; validate in an Unreal 5.4 project before relying on it. The actor expects the Engine basic cube asset to be available.

## Suggested validation
1. Add the actor class to an Unreal level.
2. Change Layout through all six enum values and confirm geometry regenerates.
3. Hit the sample breakable prop and verify health, fragment release and cleanup. Change the layout at runtime and confirm old debris/timers are cleared before the new sample prop is bound.
4. Verify collision and fragment physics with a test pawn/vehicle.
5. Check actor construction repeatedly for duplicate components or editor warnings.
6. Profile collision and debris draw/physics cost on the target Android device before adding detail.
