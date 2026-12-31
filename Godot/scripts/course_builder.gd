extends Node3D
class_name CRCourseBuilder

const COURSE_NAMES := [
	"CRASH LAB",
	"CONSTRUCTION SITE",
	"INDUSTRIAL YARD",
	"MOUNTAIN PASS",
	"DESERT PROVING GROUND",
	"URBAN DISTRICT"
]

var course_index := 0
var _generated: Node3D
var _surface_noise: NoiseTexture2D

func _ready() -> void:
	_surface_noise = NoiseTexture2D.new()
	_surface_noise.width = 256
	_surface_noise.height = 256
	_surface_noise.seamless = true
	var noise := FastNoiseLite.new()
	noise.noise_type = FastNoiseLite.TYPE_SIMPLEX
	noise.frequency = 0.045
	noise.fractal_octaves = 4
	noise.fractal_gain = 0.52
	_surface_noise.noise = noise
	_build_course()

func next_course() -> void:
	course_index = (course_index + 1) % COURSE_NAMES.size()
	_build_course()

func get_course_name() -> String:
	return COURSE_NAMES[course_index]

func _build_course() -> void:
	if is_instance_valid(_generated):
		_generated.queue_free()
	_generated = Node3D.new()
	_generated.name = "GeneratedCourse"
	add_child(_generated)
	_add_box("Ground", Vector3(0,-0.5,0), Vector3(180,1,180), Color(0.20,0.23,0.25))
	_add_boundaries()
	_build_road_surface()
	match course_index:
		0: _build_lab()
		1: _build_construction()
		2: _build_industrial()
		3: _build_mountain()
		4: _build_desert()
		5: _build_city()
	_add_destructible_crate(Vector3(10,0.9,-8), Vector3(2.4,1.8,2.4))
	_add_destructible_crate(Vector3(-14,0.7,24), Vector3(2.0,1.4,2.0))


func _build_road_surface() -> void:
	_add_box("MainAsphaltRoad", Vector3(0, 0.035, 0), Vector3(15.5, 0.12, 148), Color(0.075, 0.085, 0.095))
	_add_box("RoadEdgeLeft", Vector3(-7.35, 0.105, 0), Vector3(0.16, 0.025, 146), Color(0.82, 0.82, 0.76))
	_add_box("RoadEdgeRight", Vector3(7.35, 0.105, 0), Vector3(0.16, 0.025, 146), Color(0.82, 0.82, 0.76))
	for i in range(18):
		var z := -68.0 + float(i) * 8.0
		_add_box("CenterLaneMark", Vector3(0, 0.112, z), Vector3(0.18, 0.025, 4.0), Color(0.94, 0.88, 0.58))
	for side in [-1.0, 1.0]:
		for i in range(8):
			var z := -56.0 + float(i) * 16.0
			_add_box("RoadReflector", Vector3(side * 8.2, 0.28, z), Vector3(0.22, 0.56, 0.22), Color(0.9, 0.72, 0.22))

func _add_boundaries() -> void:
	var wall_color := Color(0.36,0.39,0.42)
	_add_box("NorthWall", Vector3(0,1,-76), Vector3(150,2,2), wall_color)
	_add_box("SouthWall", Vector3(0,1,76), Vector3(150,2,2), wall_color)
	_add_box("WestWall", Vector3(-76,1,0), Vector3(2,2,150), wall_color)
	_add_box("EastWall", Vector3(76,1,0), Vector3(2,2,150), wall_color)

func _build_lab() -> void:
	for i in range(5):
		_add_box("LabPillar", Vector3(-18 + i * 9, 2, -18), Vector3(1.2,4,1.2), Color(0.35,0.42,0.5))
		_add_box("LabBarrier", Vector3(-15 + i * 7, 0.55, 10), Vector3(5,1.1,0.8), Color(0.95,0.58,0.08))
	_add_box("ConcreteBlock", Vector3(0,1.0,-38), Vector3(8,2,2), Color(0.5,0.52,0.55))
	_add_box("TestRamp", Vector3(18,0.5,-5), Vector3(8,1,12), Color(0.25,0.28,0.32), Vector3(-0.18,0,0))

func _build_construction() -> void:
	for i in range(7):
		_add_box("ConcreteBlock", Vector3(-24 + i * 8, 0.8, -16), Vector3(4,1.6,3), Color(0.57,0.52,0.42))
		_add_box("SteelStack", Vector3(-24 + i * 8, 1.2, 22), Vector3(3,2.4,3), Color(0.22,0.34,0.48))
	_add_box("Ramp", Vector3(0,0.8,-40), Vector3(14,1.6,14), Color(0.45,0.42,0.36), Vector3(-0.20,0,0))
	_add_box("Container", Vector3(35,2,0), Vector3(8,4,22), Color(0.65,0.25,0.13))

func _build_industrial() -> void:
	for i in range(4):
		_add_box("Warehouse", Vector3(-30 + i * 20,3,-35), Vector3(12,6,10), Color(0.32,0.37,0.42))
		_add_box("SteelCrate", Vector3(-30 + i * 20,1,15), Vector3(5,2,5), Color(0.55,0.58,0.61))
	_add_box("PipeRack", Vector3(0,1.5,40), Vector3(28,3,4), Color(0.25,0.30,0.34))
	_add_box("Barrier", Vector3(0,0.7,-5), Vector3(26,1.4,1), Color(0.9,0.52,0.06))

func _build_mountain() -> void:
	for i in range(9):
		var z := -54.0 + i * 13.0
		var x := sin(float(i) * 0.72) * 18.0
		_add_box("RockWallL", Vector3(x - 11,2,z), Vector3(5,4,16), Color(0.34,0.31,0.28), Vector3(0,0.1,0.12))
		_add_box("RockWallR", Vector3(x + 11,2,z), Vector3(5,4,16), Color(0.37,0.34,0.30), Vector3(0,0.1,-0.12))
	_add_box("MountainRamp", Vector3(0,0.9,55), Vector3(18,1.8,18), Color(0.42,0.38,0.31), Vector3(-0.12,0,0))

func _build_desert() -> void:
	for i in range(8):
		var x := -35.0 + float(i) * 10.0
		_add_box("Sandstone", Vector3(x,1.4,-20), Vector3(4,2.8,5), Color(0.72,0.56,0.34))
		_add_box("PracticeBarrier", Vector3(x,0.6,18), Vector3(3,1.2,1), Color(0.84,0.68,0.42))
	_add_box("JumpRamp", Vector3(0,0.8,-48), Vector3(18,1.6,16), Color(0.78,0.61,0.39), Vector3(-0.22,0,0))
	_add_box("Rock", Vector3(32,1.8,38), Vector3(9,3.6,8), Color(0.49,0.37,0.25))

func _build_city() -> void:
	for i in range(5):
		for j in range(3):
			var x := -42.0 + float(i) * 21.0
			var z := -42.0 + float(j) * 42.0
			_add_box("CityBuilding", Vector3(x,5,z), Vector3(13,10,17), Color(0.31 + 0.035 * float(j),0.34,0.39))
	for i in range(8):
		_add_box("RoadBarrier", Vector3(-28 + i * 8,0.55,5), Vector3(4,1.1,0.7), Color(0.92,0.53,0.07))
	_add_box("BusStopBlock", Vector3(42,1.4,28), Vector3(8,2.8,4), Color(0.16,0.31,0.42))

func _add_destructible_crate(pos: Vector3, size: Vector3) -> void:
	var crate := RigidBody3D.new()
	crate.set_script(load("res://scripts/damageable_prop.gd"))
	crate.name = "DestructibleCrate"
	crate.position = pos
	crate.mass = 95.0
	var main_shape := CollisionShape3D.new()
	main_shape.name = "CollisionShape3D"
	var box_shape := BoxShape3D.new()
	box_shape.size = size
	main_shape.shape = box_shape
	crate.add_child(main_shape)
	var main_mesh := MeshInstance3D.new()
	var box_mesh := BoxMesh.new()
	box_mesh.size = size
	main_mesh.mesh = box_mesh
	var crate_material := StandardMaterial3D.new()
	crate_material.albedo_color = Color(0.72,0.28,0.12)
	crate_material.roughness = 0.9
	main_mesh.material_override = crate_material
	crate.add_child(main_mesh)
	var paths: Array[NodePath] = []
	for i in range(6):
		var fragment := RigidBody3D.new()
		fragment.name = "Fragment%d" % i
		fragment.position = Vector3((float(i % 3) - 1.0) * size.x * 0.25, (float(i / 3) - 0.5) * size.y * 0.45, 0)
		fragment.mass = 8.0
		fragment.freeze = true
		fragment.visible = false
		var fshape := CollisionShape3D.new()
		var fbox := BoxShape3D.new()
		fbox.size = Vector3(size.x * 0.32, size.y * 0.45, size.z * 0.8)
		fshape.shape = fbox
		fragment.add_child(fshape)
		var fmesh := MeshInstance3D.new()
		var fboxmesh := BoxMesh.new()
		fboxmesh.size = fbox.size
		fmesh.mesh = fboxmesh
		fmesh.material_override = crate_material
		fragment.add_child(fmesh)
		crate.add_child(fragment)
		paths.append(NodePath(fragment.name))
	crate.set("fragment_paths", paths)
	_generated.add_child(crate)

func _add_box(label: String, pos: Vector3, size: Vector3, color: Color, angles: Vector3 = Vector3.ZERO) -> void:
	var body := StaticBody3D.new()
	body.name = label
	body.position = pos
	body.rotation = angles
	var collision := CollisionShape3D.new()
	var shape := BoxShape3D.new()
	shape.size = size
	collision.shape = shape
	body.add_child(collision)
	var visual := MeshInstance3D.new()
	var mesh := BoxMesh.new()
	mesh.size = size
	visual.mesh = mesh
	var material := StandardMaterial3D.new()
	material.albedo_color = color
	material.albedo_texture = _surface_noise
	material.roughness = 0.86
	material.uv1_triplanar = true
	material.uv1_triplanar_sharpness = 4.0
	visual.material_override = material
	body.add_child(visual)
	_generated.add_child(body)
