extends RigidBody3D
class_name CRDetachablePart

@export var break_impulse := 1800.0
@export var cleanup_seconds := 30.0
var attached := true
var _home_transform: Transform3D
var _home_parent: Node

func _ready() -> void:
	_home_transform = transform
	_home_parent = get_parent()
	freeze = true
	contact_monitor = true
	max_contacts_reported = 4

func detach(impulse: Vector3) -> void:
	if not attached:
		return
	attached = false
	var scene_root := get_tree().current_scene
	if is_instance_valid(scene_root) and get_parent() != scene_root:
		reparent(scene_root, true)
	freeze = false
	apply_central_impulse(impulse.limit_length(break_impulse))
	await get_tree().create_timer(cleanup_seconds).timeout
	if not attached:
		queue_free()

func repair_part() -> void:
	attached = true
	freeze = true
	linear_velocity = Vector3.ZERO
	angular_velocity = Vector3.ZERO
	if is_instance_valid(_home_parent):
		if get_parent() != _home_parent:
			reparent(_home_parent, false)
		transform = _home_transform
