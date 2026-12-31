extends RigidBody3D
class_name CRVehicle

@export var engine_force := 12500.0
@export var steering_torque := 4200.0
@export var max_speed := 48.0
@export var brake_strength := 18.0
@export var impact_threshold := 7.0
@export var body_health := 100.0

var throttle := 0.0
var steer := 0.0
var braking := false
var impact_events := 0
var damaged_panels: Dictionary = {}

@onready var body_mesh: MeshInstance3D = $BodyMesh
@onready var damage_label: Label3D = $DamageLabel

func _ready() -> void:
	contact_monitor = true
	max_contacts_reported = 12
	continuous_cd = true
	body_entered.connect(_on_body_entered)
	_update_hud()

func set_controls(accel: float, steering: float, brake: bool) -> void:
	throttle = clampf(accel, -1.0, 1.0)
	steer = clampf(steering, -1.0, 1.0)
	braking = brake

func _physics_process(_delta: float) -> void:
	# Keyboard/gamepad fallback for desktop testing; mobile touch controls are a later stage.
	if not Input.is_action_pressed("ui_up") and not Input.is_action_pressed("ui_down"):
		throttle = 0.0
	else:
		throttle = Input.get_axis("ui_down", "ui_up")
	steer = Input.get_axis("ui_left", "ui_right")
	braking = Input.is_action_pressed("ui_accept")
	var forward := -global_transform.basis.z
	var forward_speed := linear_velocity.dot(forward)
	if absf(forward_speed) < max_speed:
		apply_central_force(forward * throttle * engine_force)
	if absf(forward_speed) > 0.8:
		apply_torque(Vector3.UP * -steer * steering_torque * signf(forward_speed))
	if braking:
		apply_central_force(-linear_velocity * mass * brake_strength)
		apply_torque(-angular_velocity * mass * 8.0)
	linear_damp = 0.12
	angular_damp = 1.4

func _on_body_entered(other: Node) -> void:
	var impact_speed := linear_velocity.length()
	if impact_speed < impact_threshold:
		return
	impact_events += 1
	var severity := clampf((impact_speed - impact_threshold) / 28.0, 0.05, 0.65)
	body_health = maxf(0.0, body_health - severity * 24.0)
	_apply_visual_damage(severity)
	_update_hud()
	if other is RigidBody3D:
		other.apply_central_impulse(linear_velocity * other.mass * 0.12)

func _apply_visual_damage(severity: float) -> void:
	# Prototype deformation: localized visual panel changes. Replace with authored deformable meshes.
	var panel := ["front", "rear", "left", "right"][impact_events % 4]
	damaged_panels[panel] = minf(1.0, float(damaged_panels.get(panel, 0.0)) + severity)
	var amount: float = damaged_panels[panel]
	if panel == "front":
		body_mesh.position.z = minf(0.34, amount * 0.55)
	elif panel == "rear":
		body_mesh.position.z = -minf(0.34, amount * 0.55)
	elif panel == "left":
		body_mesh.position.x = minf(0.22, amount * 0.35)
	else:
		body_mesh.position.x = -minf(0.22, amount * 0.35)

func repair() -> void:
	body_health = 100.0
	impact_events = 0
	damaged_panels.clear()
	body_mesh.position = Vector3(0, 0.72, 0)
	_update_hud()

func _update_hud() -> void:
	if is_instance_valid(damage_label):
		damage_label.text = "BODY: %d%%  |  IMPACTS: %d" % [roundi(body_health), impact_events]
