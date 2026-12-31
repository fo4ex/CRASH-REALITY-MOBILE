# Large structural destruction with Chaos Geometry Collections

`UCRStructuralDestructionComponent` routes vehicle impacts to Unreal Engine 5.4 Geometry Collection components using Chaos external or internal strain. It uses the Geometry Collection's authored cluster hierarchy and connection graph to propagate damage through neighboring pieces, allowing fractured structural assets to break in stages rather than behaving like a single prop.

## Engine and project requirements

- Unreal Engine 5.4.
- The Geometry Collection and Chaos Solver plugins enabled in the project.
- `GeometryCollectionEngine` added as a runtime module dependency.
- A Geometry Collection asset authored in the Unreal Editor. The component does not create or fracture the asset at runtime.

The repository enables the required plugins, adds the runtime module dependency, and exposes a `UCRStructuralDestructionComponent` subobject on the greybox course actor. The controller automatically discovers Geometry Collection components added to that actor or configured explicitly in its binding array.

## Author a structural asset

1. Create a building section, wall, concrete support, bridge section or other structural mesh in the Unreal Editor.
2. Convert it to a Geometry Collection and fracture it into pieces using the Fracture tools.
3. Create a cluster hierarchy so the object can first crack into larger sections and then into smaller debris.
4. Generate/configure a Connection Graph so neighboring pieces have structural connections.
5. Configure cluster damage thresholds and collision settings on the Geometry Collection asset.
6. Add the Geometry Collection component to the structure actor and assign the authored asset.

Damage propagation works through the asset's connection graph. If a collection has no meaningful clusters or connections, the code cannot invent realistic structural supports for it.

## Runtime setup

1. Add `UCRStructuralDestructionComponent` to the same actor as the Geometry Collection component, or add it to a parent actor that owns the collection components.
2. Leave `bAutoDiscoverGeometryCollections` enabled to discover collection components on the owner, or add explicit entries to `Collections`.
3. Give each binding a stable `CollectionId`.
4. Tune `MinimumImpactImpulse`, `StrainPerImpulseUnit`, `MaximumStrainPerImpact`, and `StrainRadiusCm` for the asset scale.
5. Tune `PropagationDepth` and `PropagationFactor`. Greater depth follows more connection levels; a smaller propagation factor attenuates strain as it travels.
6. Keep `bUseInternalStrain` disabled for the normal external impact path. Enable it only for gameplay systems that deliberately need internal strain behavior.
7. Ensure the Geometry Collection has collision enabled, is set to simulate physics, and can generate hit notifications.
8. Bind `OnStructuralStrainApplied` for telemetry, damage UI, or additional effects.

## Runtime API

- `BindGeometryCollections` discovers/binds configured Geometry Collection components and subscribes to hit events.
- `ApplyImpactToCollection` scales a collision impulse into a capped Chaos strain value and applies it to the selected piece.
- `ApplyStrainToCollection` applies a caller-supplied strain value directly.
- `GetBoundCollectionCount` reports how many collections are currently bound.
- `OnStructuralStrainApplied` reports the collection, its ID, the selected piece index, strain and impact location.

Collision callbacks use `FHitResult::Item` as the Geometry Collection piece index. The owning actor must contain the Geometry Collection component; components on separate child actors need their own controller or an explicit integration. The Blueprint API accepts the collection, piece index, world impact point and impulse magnitude. If an external Blueprint caller does not supply a valid piece index, the component falls back to the collection's root index. For swept hits with zero normal impulse, a coarse momentum estimate is made from the other simulating body's contact-point velocity and mass; use `ApplyImpactToCollection` with a calibrated value when a better impact measurement is available.

## Relationship to the existing environment-destruction prototype

`UCREnvironmentDestructionComponent` remains useful for small authored props and lightweight debris made from separate primitive components. Use `UCRStructuralDestructionComponent` and Geometry Collections for large fractured walls, building sections and structural assemblies where cluster hierarchy and graph-based strain propagation matter.

## Limitations

This adds the runtime controller and project dependencies, not finished building assets. No fractured building Geometry Collection assets are included in the repository yet; those require the Unreal Editor's Fracture workflow and per-asset authoring. The component applies strain and propagation parameters but does not calculate engineering-grade structural integrity or generate a support graph automatically. It has not yet been compiled or tested in Unreal Engine 5.4 in this environment. Destruction density, cluster thresholds, physics cost and debris cleanup still require in-engine tuning and Android profiling.
