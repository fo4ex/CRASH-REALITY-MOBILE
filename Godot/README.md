# CRASH REALITY MOBILE — Godot 4 port

This directory starts a parallel Godot 4 project; the original Unreal project is retained unchanged.

## Current prototype
- Godot 4 project configuration using the mobile-compatible Compatibility renderer.
- RigidBody3D vehicle prototype with acceleration, steering torque, braking and impact detection.
- Prototype visual damage state and repair reset.
- Follow camera and a simple test barrier.

## Important limitations
This is a foundation, not an Unreal/BeamNG-equivalent finished game. The current vehicle uses a rigid-body approximation, not a four-wheel suspension simulation. Visual damage currently offsets a single body mesh; it is not true mesh deformation and does not update collision geometry. No final vehicle art, authored fracture assets, audio, touch UI, or Android export/signing configuration is included yet.

## Next implementation stages
1. Replace the single-body approximation with a four-wheel raycast vehicle and suspension.
2. Add panel-specific deformable mesh data and collision refresh strategy.
3. Add detachable parts, glass states, debris and breakable props.
4. Add touch controls, camera modes, menus and course selection.
5. Profile on real Android hardware and configure a reproducible Android export pipeline.
