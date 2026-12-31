# CRASH REALITY MOBILE — Godot 4 port

This is a parallel Godot project; the Unreal source remains preserved in the repository.

## Included prototype systems
- Godot 4 project configured for the mobile Compatibility renderer.
- VehicleBody3D + VehicleWheel3D suspension/traction architecture.
- Touch-screen control script (left steering region, right throttle/brake regions).
- Impact health and visible prototype panel displacement.
- Reusable destructible rigid-body prop script with authored fragment support.
- Reusable glass state controller (intact/cracked/shattered) with authored shards.
- Reusable detachable-part script.
- Follow camera and test course.

## Not yet a finished game
These scripts are initial implementation foundations and have not been compiled or run in the Godot editor in this environment. The current car scene, art, and damage visuals still require integration and validation. The damage displacement is not true mesh vertex deformation; glass and fragments require authored meshes; the car requires wheel nodes and tuning. No APK is produced by these source commits.

## Remaining integration work
- Add four wheel nodes and tune suspension, tire friction, steering and engine values.
- Wire touch controls into the main scene and test multi-touch on Android.
- Add deformable mesh data, per-panel collision updates, vehicle parts and glass assets.
- Build courses, UI, audio, graphics presets, save/settings and Android export/signing.
- Run Godot headless validation and export/debug on real Android hardware.
