extends Node3D
class_name CRGlassState

enum State { INTACT, CRACKED, SHATTERED }
@export var cracked_visual: Node3D
@export var shards: Array[Node3D] = []
@export var crack_threshold := 8.0
@export var shatter_threshold := 15.0
var state := State.INTACT

func apply_impact(speed: float, impulse_direction: Vector3) -> void:
	if speed >= shatter_threshold and state != State.SHATTERED:
		_shatter(impulse_direction)
	elif speed >= crack_threshold and state == State.INTACT:
		state = State.CRACKED
		if is_instance_valid(cracked_visual):
			cracked_visual.visible = true

func _shatter(direction: Vector3) -> void:
	state = State.SHATTERED
	if is_instance_valid(cracked_visual):
		cracked_visual.visible = false
	for shard in shards:
		shard.visible = true
		if shard is RigidBody3D:
			shard.freeze = false
			shard.apply_central_impulse(direction.normalized() * randf_range(0.5, 2.5))

func repair_glass() -> void:
	state = State.INTACT
	if is_instance_valid(cracked_visual):
		cracked_visual.visible = false
	for shard in shards:
		shard.visible = false
		if shard is RigidBody3D:
			shard.freeze = true
			shard.linear_velocity = Vector3.ZERO
			shard.angular_velocity = Vector3.ZERO
