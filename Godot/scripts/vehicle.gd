extends RigidBody3D
class_name CRVehicle

@export var engine_force := 10500.0
@export var brake_force := 14500.0
@export var max_speed := 58.0
@export var steering_limit := 0.52
@export var steering_response := 2.8
@export var suspension_rest_length := 0.28
@export var suspension_travel := 0.18
@export var wheel_radius := 0.38
@export var suspension_stiffness := 18000.0
@export var suspension_damping := 2800.0
@export var tire_grip := 1.25
@export var lateral_stiffness := 6200.0
@export var impact_threshold := 6.0
@export var body_health := 100.0
@export var gear_ratios: Array[float] = [3.20, 2.15, 1.55, 1.18, 0.92, 0.74]
@export var final_drive := 3.7
@export var redline_rpm := 6800.0

var throttle := 0.0
var steer_input := 0.0
var braking := false
var impact_events := 0
var damaged_panels: Dictionary = {}
var detached_parts: Array[CRDetachablePart] = []
var _steering_angle := 0.0
var _last_impact_ms := 0
var _base_mesh: Mesh
var _spawn_transform: Transform3D
var engine_rpm := 900.0
var current_gear := 1
var wheel_health: Array[float] = [100.0, 100.0, 100.0, 100.0]
var _shift_timer := 0.0

@onready var body_mesh: MeshInstance3D = $BodyMesh
@onready var damage_label: Label3D = $DamageLabel
@onready var wheel_rays: Array[RayCast3D] = [
	$WheelFL, $WheelFR, $WheelRL, $WheelRR
]
@onready var wheel_visuals: Array[Node3D] = [
	$WheelFL/VisualWheel, $WheelFR/VisualWheel,
	$WheelRL/VisualWheel, $WheelRR/VisualWheel
]

func _ready() -> void:
	contact_monitor = true
	max_contacts_reported = 16
	continuous_cd = true
	_base_mesh = body_mesh.mesh
	_spawn_transform = global_transform
	body_entered.connect(_on_body_entered)
	for ray in wheel_rays:
		ray.enabled = true
		ray.target_position = Vector3.DOWN * (wheel_radius + suspension_rest_length + suspension_travel)
		ray.collision_mask = 1
	_update_hud()

func set_controls(accel: float, steering_value: float, brake_value: bool) -> void:
	throttle = clampf(accel, -1.0, 1.0)
	steer_input = clampf(steering_value, -1.0, 1.0)
	braking = brake_value

func _physics_process(delta: float) -> void:
	var effective_throttle := throttle
	var effective_steer := steer_input
	var effective_brake := braking or Input.is_action_pressed("ui_accept")	
	var key_throttle := Input.get_axis("ui_down", "ui_up")
	var key_steer := Input.get_axis("ui_left", "ui_right")
	if absf(key_throttle) > 0.01:
		effective_throttle = key_throttle
	if absf(key_steer) > 0.01:
		effective_steer = key_steer
	if Input.is_action_pressed("ui_accept"):
		effective_brake = true
	_steering_angle = move_toward(_steering_angle, -effective_steer * steering_limit, steering_response * delta)
	var forward := -global_transform.basis.z.normalized()
	var speed := linear_velocity.dot(forward)
	var drive_factor := _update_powertrain(delta, speed)
	var wheel_drive_count := 4.0
	var drive_per_wheel := engine_force * effective_throttle * drive_factor / wheel_drive_count
	var brake_per_wheel := brake_force / wheel_drive_count
	var up_axis := global_transform.basis.y.normalized()
	var right_axis := global_transform.basis.x.normalized()

	for index in range(wheel_rays.size()):
		var ray := wheel_rays[index]
		ray.force_raycast_update()
		var visual := wheel_visuals[index]
		var suspension_length := suspension_rest_length + suspension_travel
		if ray.is_colliding():
			var hit_point := ray.get_collision_point()
			var hit_normal := ray.get_collision_normal().normalized()
			var ray_origin := ray.global_position
			var hit_distance := ray_origin.distance_to(hit_point)
			suspension_length = clampf(hit_distance - wheel_radius, 0.0, suspension_rest_length + suspension_travel)
			var compression := clampf(suspension_rest_length - suspension_length, 0.0, suspension_travel)
			var offset := hit_point - global_position
			var point_velocity := linear_velocity + angular_velocity.cross(offset)
			var suspension_velocity := -point_velocity.dot(up_axis)
			var suspension_factor := lerpf(0.42, 1.0, wheel_health[index] / 100.0)
			var spring_force := maxf(0.0, suspension_stiffness * suspension_factor * compression + suspension_damping * suspension_velocity)
			spring_force = minf(spring_force, 55000.0)
			var normal_force := maxf(0.0, spring_force * maxf(0.35, hit_normal.dot(up_axis)))
			var wheel_forward := forward
			var wheel_right := right_axis
			if index < 2:
				var steering_basis := Basis(up_axis, _steering_angle)
				wheel_forward = (steering_basis * forward).normalized()
				wheel_right = (steering_basis * right_axis).normalized()
			var tire_right := (wheel_right - hit_normal * wheel_right.dot(hit_normal)).normalized()
			var tire_forward := (wheel_forward - hit_normal * wheel_forward.dot(hit_normal)).normalized()
			var lateral_speed := point_velocity.dot(tire_right)
			var forward_speed := point_velocity.dot(tire_forward)
			var lateral_force := -lateral_speed * lateral_stiffness
			var longitudinal_force := drive_per_wheel
			if Input.is_action_pressed("ui_cancel"):
				longitudinal_force -= signf(forward_speed) * minf(brake_per_wheel * 1.35, absf(forward_speed) * 1200.0)
			if effective_brake:
				longitudinal_force -= signf(forward_speed) * minf(brake_per_wheel, absf(forward_speed) * 900.0)
			else:
				longitudinal_force -= forward_speed * 18.0
			var tire_force := tire_right * lateral_force + tire_forward * longitudinal_force
			var wheel_grip := tire_grip * lerpf(0.35, 1.0, wheel_health[index] / 100.0)
			tire_force = tire_force.limit_length(normal_force * wheel_grip)
			apply_force(up_axis * spring_force + tire_force, offset)
		visual.position.y = -suspension_length
		visual.rotation.y = _steering_angle if index < 2 else 0.0
		visual.rotate_object_local(Vector3.RIGHT, -speed * delta / maxf(wheel_radius, 0.1))

	if absf(speed) > max_speed:
		apply_central_force(-forward * signf(speed) * (absf(speed) - max_speed) * mass * 3.0)
	apply_central_force(-linear_velocity * 1.8)
	apply_torque(-angular_velocity * 70.0)

func _on_body_entered(other: Node) -> void:
	var now := Time.get_ticks_msec()
	if now - _last_impact_ms < 180:
		return
	_last_impact_ms = now
	var relative_velocity := linear_velocity
	if other is RigidBody3D:
		relative_velocity -= other.linear_velocity
	var local_contact := Vector3.ZERO
	var impact_normal := -relative_velocity.normalized()
	if get_contact_count() > 0:
		local_contact = get_contact_local_position(0)
		impact_normal = (global_transform.basis * get_contact_local_normal(0)).normalized()
	var impact_speed := absf(relative_velocity.dot(impact_normal))
	if impact_speed < impact_threshold:
		return
	impact_events += 1
	var severity := clampf((impact_speed - impact_threshold) / 30.0, 0.04, 0.75)
	body_health = maxf(0.0, body_health - severity * 21.0)
	var wheel_index := _get_nearest_wheel_index(local_contact)
	wheel_health[wheel_index] = maxf(20.0, wheel_health[wheel_index] - severity * 48.0)
	var local_motion := global_transform.basis.inverse() * relative_velocity.normalized()
	var local_inward := global_transform.basis.inverse() * -impact_normal
	var windshield := get_node_or_null("Windshield")
	if is_instance_valid(windshield) and windshield.has_method("apply_impact"):
		windshield.apply_impact(impact_speed, -impact_normal)
	_apply_visual_damage(severity, local_motion, local_contact, local_inward)
	if severity > 0.18:
		for child in get_children():
			if child is CRDetachablePart and child.attached:
				if not detached_parts.has(child):
					detached_parts.append(child)
				child.detach(-linear_velocity * child.mass * 0.35 + Vector3.UP * child.mass * 2.0)
	_update_hud()
	if other is RigidBody3D:
		other.apply_central_impulse(linear_velocity * other.mass * 0.07)

func _get_nearest_wheel_index(local_point: Vector3) -> int:
	var nearest_index := 0
	var nearest_distance := INF
	for index in range(wheel_rays.size()):
		var wheel_position := to_local(wheel_rays[index].global_position)
		var distance := wheel_position.distance_squared_to(local_point)
		if distance < nearest_distance:
			nearest_distance = distance
			nearest_index = index
	return nearest_index

func _apply_visual_damage(severity: float, local_motion: Vector3, local_contact: Vector3, local_inward: Vector3) -> void:
	var panel := "front" if absf(local_motion.z) > absf(local_motion.x) and local_motion.z < 0.0 else "rear" if absf(local_motion.z) > absf(local_motion.x) else "left" if local_motion.x < 0.0 else "right"
	damaged_panels[panel] = minf(1.0, float(damaged_panels.get(panel, 0.0)) + severity)
	var impact_point := local_contact
	if impact_point.length_squared() < 0.0001:
		impact_point = Vector3(local_motion.x * 0.82, 0.12, local_motion.z * 1.78)
	impact_point.x = clampf(impact_point.x, -0.95, 0.95)
	impact_point.y = clampf(impact_point.y, -0.05, 0.55)
	impact_point.z = clampf(impact_point.z, -1.9, 1.9)
	_deform_body(impact_point, local_inward.normalized(), 1.05, 0.46 * severity)
	_update_hud()

func _deform_body(center: Vector3, inward: Vector3, radius: float, depth: float) -> void:
	if not (_base_mesh is ArrayMesh or _base_mesh is PrimitiveMesh):
		return
	var source := body_mesh.mesh
	var deformed := ArrayMesh.new()
	for surface_index in range(source.get_surface_count()):
		var arrays: Array = source.surface_get_arrays(surface_index)
		var vertices: PackedVector3Array = arrays[Mesh.ARRAY_VERTEX]
		if vertices.is_empty():
			continue
		for i in range(vertices.size()):
			var distance := vertices[i].distance_to(center)
			if distance < radius:
				var falloff := pow(1.0 - distance / radius, 2.0)
				vertices[i] += inward * depth * falloff
		arrays[Mesh.ARRAY_VERTEX] = vertices
		var indices: PackedInt32Array = arrays[Mesh.ARRAY_INDEX]
		var normals := PackedVector3Array()
		normals.resize(vertices.size())
		if indices.size() > 0:
			for t in range(0, indices.size() - 2, 3):
				var a := indices[t]
				var b := indices[t + 1]
				var c := indices[t + 2]
				var n := (vertices[b] - vertices[a]).cross(vertices[c] - vertices[a]).normalized()
				normals[a] += n
				normals[b] += n
				normals[c] += n
		else:
			for t in range(0, vertices.size() - 2, 3):
				var n := (vertices[t + 1] - vertices[t]).cross(vertices[t + 2] - vertices[t]).normalized()
				normals[t] = n
				normals[t + 1] = n
				normals[t + 2] = n
		for i in range(normals.size()):
			normals[i] = normals[i].normalized()
		arrays[Mesh.ARRAY_NORMAL] = normals
		deformed.add_surface_from_arrays(source.surface_get_primitive_type(surface_index), arrays)
		var material := source.surface_get_material(surface_index)
		if material:
			deformed.surface_set_material(surface_index, material)
	body_mesh.mesh = deformed

func repair() -> void:
	for part in detached_parts:
		if is_instance_valid(part):
			part.repair_part()
	detached_parts.clear()
	body_health = 100.0
	impact_events = 0
	wheel_health = [100.0, 100.0, 100.0, 100.0]
	current_gear = 1
	engine_rpm = 900.0
	damaged_panels.clear()
	var windshield := get_node_or_null("Windshield")
	if is_instance_valid(windshield) and windshield.has_method("repair_glass"):
		windshield.repair_glass()
	body_mesh.mesh = _base_mesh
	body_mesh.position = Vector3(0, 0.25, 0)
	_update_hud()

func _update_powertrain(delta: float, signed_speed: float) -> float:
	_shift_timer = maxf(0.0, _shift_timer - delta)
	var ratio := gear_ratios[clampi(current_gear - 1, 0, gear_ratios.size() - 1)]
	var wheel_rpm := absf(signed_speed) / maxf(wheel_radius, 0.1) * 60.0 / TAU
	engine_rpm = clampf(900.0 + wheel_rpm * ratio * final_drive, 900.0, redline_rpm)
	if _shift_timer <= 0.0:
		if engine_rpm > redline_rpm * 0.91 and current_gear < gear_ratios.size():
			current_gear += 1
			_shift_timer = 0.35
		elif engine_rpm < 1700.0 and current_gear > 1 and absf(signed_speed) > 4.0:
			current_gear -= 1
			_shift_timer = 0.25
		ratio = gear_ratios[clampi(current_gear - 1, 0, gear_ratios.size() - 1)]
	var torque_curve := clampf(1.0 - absf(engine_rpm - 3600.0) / 8500.0, 0.55, 1.0)
	return torque_curve * ratio / gear_ratios[0]

func get_gear_label() -> String:
	return "R" if throttle < -0.15 else str(current_gear)

func reset_vehicle() -> void:
	repair()
	global_transform = _spawn_transform
	linear_velocity = Vector3.ZERO
	angular_velocity = Vector3.ZERO
	sleeping = false

func get_speed_kmh() -> int:
	return roundi(linear_velocity.length() * 3.6)

func _update_hud() -> void:
	if is_instance_valid(damage_label):
		damage_label.text = "BODY %d%%  |  HITS %d  |  %d km/h" % [roundi(body_health), impact_events, get_speed_kmh()]
