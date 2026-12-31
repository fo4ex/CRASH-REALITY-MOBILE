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

func detach(impulse: Vector3) -> void:
	if not attached:
		return
	attached = false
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
		get_parent().remove_child(self)
		_home_parent.add_child(self)
	transform = _home_transform
