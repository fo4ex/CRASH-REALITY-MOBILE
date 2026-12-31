extends Camera3D

@export var target_path: NodePath
@export var follow_distance := 8.5
@export var follow_height := 4.2
@export var follow_speed := 5.0

var target: Node3D

func _ready() -> void:
	if not target_path.is_empty():
		target = get_node_or_null(target_path) as Node3D
	current = true

func _physics_process(delta: float) -> void:
	if not is_instance_valid(target):
		return
	var desired := target.global_position + target.global_transform.basis.z * follow_distance + Vector3.UP * follow_height
	global_position = global_position.lerp(desired, clampf(delta * follow_speed, 0.0, 1.0))
	look_at(target.global_position + Vector3.UP * 0.8, Vector3.UP)
