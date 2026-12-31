extends VehicleBody3D
class_name CRVehicle

@export var engine_power := 1150.0
@export var brake_power := 38.0
@export var max_steering := 0.48
@export var steering_response := 3.5
@export var impact_threshold := 6.0
@export var body_health := 100.0

var throttle := 0.0
var steer_input := 0.0
var braking := false
var impact_events := 0
var damaged_panels: Dictionary = {}
var _last_impact_ms := 0

@onready var body_mesh: MeshInstance3D = $BodyMesh
@onready var damage_label: Label3D = $DamageLabel

func _ready() -> void:
	contact_monitor = true
	max_contacts_reported = 16
	body_entered.connect(_on_body_entered)
	_update_hud()

func set_controls(accel: float, steering: float, brake: bool) -> void:
	throttle = clampf(accel, -1.0, 1.0)
	steer_input = clampf(steering, -1.0, 1.0)
	braking = brake

func _physics_process(delta: float) -> void:
	engine_force = throttle * engine_power
	brake = brake_power if braking else 0.0
	steering = move_toward(steering, -steer_input * max_steering, steering_response * delta)
	_update_wheel_grip()

func _update_wheel_grip() -> void:
	var damage_factor := clampf(body_health / 100.0, 0.25, 1.0)
	for wheel in get_children():
		if wheel is VehicleWheel3D:
			wheel.wheel_friction_slip = 3.0 * damage_factor

func _on_body_entered(other: Node) -> void:
	var now := Time.get_ticks_msec()
	if now - _last_impact_ms < 180:
		return
	_last_impact_ms = now
	var impact_speed := linear_velocity.length()
	if impact_speed < impact_threshold:
		return
	impact_events += 1
	var severity := clampf((impact_speed - impact_threshold) / 30.0, 0.04, 0.7)
	body_health = maxf(0.0, body_health - severity * 22.0)
	_apply_visual_damage(severity)
	_update_hud()
	if other is RigidBody3D:
		other.apply_central_impulse(linear_velocity * other.mass * 0.08)

func _apply_visual_damage(severity: float) -> void:
	var panel := ["front", "rear", "left", "right"][(impact_events - 1) % 4]
	damaged_panels[panel] = minf(1.0, float(damaged_panels.get(panel, 0.0)) + severity)
	var amount: float = damaged_panels[panel]
	# Visible prototype panel displacement; true vertex-level deformation is a later asset pipeline.
	if panel == "front":
		body_mesh.position.z = minf(0.55, amount * 0.75)
	elif panel == "rear":
		body_mesh.position.z = -minf(0.55, amount * 0.75)
	elif panel == "left":
		body_mesh.position.x = minf(0.28, amount * 0.4)
	else:
		body_mesh.position.x = -minf(0.28, amount * 0.4)

func repair() -> void:
	body_health = 100.0
	impact_events = 0
	damaged_panels.clear()
	body_mesh.position = Vector3(0, 0.72, 0)
	_update_wheel_grip()
	_update_hud()

func _update_hud() -> void:
	if is_instance_valid(damage_label):
		damage_label.text = "BODY %d%%  |  HITS %d" % [roundi(body_health), impact_events]
