extends Node3D
class_name CRGlassState

enum State { INTACT, CRACKED, SHATTERED }
@export var glass_size := Vector2(1.55, 0.62)
@export var crack_threshold := 8.0
@export var shatter_threshold := 16.0
var state := State.INTACT
var cracked_visual: Node3D
var glass_visual: MeshInstance3D
var shards: Array[Node3D] = []
var _shard_parents: Dictionary = {}
var _shard_transforms: Dictionary = {}

func _ready() -> void:
	_build_windshield()

func apply_impact(speed: float, impulse_direction: Vector3) -> void:
	if speed >= shatter_threshold and state != State.SHATTERED:
		_shatter(impulse_direction)
	elif speed >= crack_threshold and state == State.INTACT:
		state = State.CRACKED
		if is_instance_valid(cracked_visual):
			cracked_visual.visible = true

func _build_windshield() -> void:
	glass_visual = MeshInstance3D.new()
	glass_visual.name = "GlassSurface"
	var quad := QuadMesh.new()
	quad.size = glass_size
	glass_visual.mesh = quad
	var glass_material := StandardMaterial3D.new()
	glass_material.albedo_color = Color(0.26,0.62,0.78,0.30)
	glass_material.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
	glass_material.roughness = 0.18
	glass_material.cull_mode = BaseMaterial3D.CULL_DISABLED
	glass_visual.material_override = glass_material
	add_child(glass_visual)

	cracked_visual = Node3D.new()
	cracked_visual.name = "CrackedOverlay"
	cracked_visual.visible = false
	add_child(cracked_visual)
	var crack_material := StandardMaterial3D.new()
	crack_material.albedo_color = Color(0.78,0.91,1.0,0.9)
	crack_material.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	for i in range(7):
		var line := MeshInstance3D.new()
		var line_mesh := BoxMesh.new()
		line_mesh.size = Vector3(0.012, glass_size.y * 0.7, 0.012)
		line.mesh = line_mesh
		line.material_override = crack_material
		line.position = Vector3(randf_range(-0.45,0.45), randf_range(-0.12,0.12), -0.012)
		line.rotation.z = randf_range(-1.2,1.2)
		cracked_visual.add_child(line)

	for row in range(2):
		for column in range(3):
			var shard := RigidBody3D.new()
			shard.name = "GlassShard_%d_%d" % [row,column]
			shard.position = Vector3((float(column)-1.0)*glass_size.x*0.28, (0.5-float(row))*glass_size.y*0.25, -0.02)
			shard.mass = 0.35
			shard.freeze = true
			shard.visible = false
			var shape_node := CollisionShape3D.new()
			var shape := BoxShape3D.new()
			shape.size = Vector3(glass_size.x*0.27, glass_size.y*0.45, 0.025)
			shape_node.shape = shape
			shard.add_child(shape_node)
			var shard_mesh := MeshInstance3D.new()
			var quad_mesh := QuadMesh.new()
			quad_mesh.size = Vector2(shape.size.x, shape.size.y)
			shard_mesh.mesh = quad_mesh
			shard_mesh.material_override = glass_material
			shard.add_child(shard_mesh)
			add_child(shard)
			shards.append(shard)
			_shard_parents[shard.get_instance_id()] = self
			_shard_transforms[shard.get_instance_id()] = shard.transform

func _shatter(direction: Vector3) -> void:
	state = State.SHATTERED
	if is_instance_valid(cracked_visual):
		cracked_visual.visible = false
	if is_instance_valid(glass_visual):
		glass_visual.visible = false
	for shard in shards:
		var scene_root := get_tree().current_scene
		if is_instance_valid(scene_root):
			shard.reparent(scene_root, true)
		shard.visible = true
		if shard is RigidBody3D:
			shard.freeze = false
			shard.apply_central_impulse(direction.normalized() * randf_range(0.8,2.8) + Vector3.UP * randf_range(0.2,1.2))

func repair_glass() -> void:
	state = State.INTACT
	if is_instance_valid(cracked_visual):
		cracked_visual.visible = false
	if is_instance_valid(glass_visual):
		glass_visual.visible = true
	for shard in shards:
		if not is_instance_valid(shard):
			continue
		if shard.get_parent() != self:
			shard.reparent(self, false)
		shard.transform = _shard_transforms.get(shard.get_instance_id(), Transform3D.IDENTITY)
		shard.visible = false
		if shard is RigidBody3D:
			shard.freeze = true
			shard.linear_velocity = Vector3.ZERO
			shard.angular_velocity = Vector3.ZERO
