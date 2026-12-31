extends RigidBody3D
class_name CRDamageableProp

@export var durability := 100.0
@export var fragment_paths: Array[NodePath] = []
@export var impulse_scale := 0.12
@export var cleanup_seconds := 25.0
var _broken := false
var _original_transform: Transform3D
var _fragments: Array[Node3D] = []

func _ready() -> void:
	_original_transform = global_transform
	contact_monitor = true
	max_contacts_reported = 8
	for path in fragment_paths:
		var node := get_node_or_null(path) as Node3D
		if node:
			_fragments.append(node)
	body_entered.connect(_on_body_entered)

func _on_body_entered(other: Node) -> void:
	if _broken:
		return
	var speed := linear_velocity.length()
	if other is RigidBody3D:
		speed = maxf(speed, other.linear_velocity.length())
	durability -= speed * 2.0
	if durability <= 0.0:
		_break_apart()

func _break_apart() -> void:
	_broken = true
	for piece in _fragments:
		piece.reparent(get_tree().current_scene, true)
		piece.visible = true
		if piece is RigidBody3D:
			piece.freeze = false
			piece.apply_central_impulse(Vector3(randf_range(-4,4), randf_range(1,5), randf_range(-4,4)) * mass * impulse_scale)
	visible = false
	var main_shape := get_node_or_null("CollisionShape3D")
	if main_shape is CollisionShape3D:
		main_shape.set_deferred("disabled", true)
	await get_tree().create_timer(cleanup_seconds).timeout
	queue_free()

func repair_prop() -> void:
	_broken = false
	durability = 100.0
	global_transform = _original_transform
	visible = true
	var main_shape := get_node_or_null("CollisionShape3D")
	if main_shape is CollisionShape3D:
		main_shape.set_deferred("disabled", false)
	for piece in _fragments:
		piece.visible = false
		if piece is RigidBody3D:
			piece.freeze = true
			piece.linear_velocity = Vector3.ZERO
			piece.angular_velocity = Vector3.ZERO
