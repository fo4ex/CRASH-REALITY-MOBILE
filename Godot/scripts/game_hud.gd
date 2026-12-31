extends CanvasLayer
class_name CRGameHUD

@export var vehicle_path: NodePath
@export var course_path: NodePath
@export var camera_path: NodePath
@export var lights_path: NodePath
@export var sun_path: NodePath

var vehicle: CRVehicle
var course: CRCourseBuilder
var follow_camera: Camera3D
var vehicle_lights: Node3D
var sun: DirectionalLight3D
var night_mode := false
var status_label: Label
var course_label: Label
var pause_button: Button
var paused := false
var camera_far := true

func _ready() -> void:
	process_mode = Node.PROCESS_MODE_ALWAYS
	vehicle = get_node_or_null(vehicle_path) as CRVehicle
	course = get_node_or_null(course_path) as CRCourseBuilder
	follow_camera = get_node_or_null(camera_path) as Camera3D
	vehicle_lights = get_node_or_null(lights_path) as Node3D
	sun = get_node_or_null(sun_path) as DirectionalLight3D
	_build_ui()

func _process(_delta: float) -> void:
	if is_instance_valid(vehicle) and is_instance_valid(status_label):
		status_label.text = "SPEED  %03d km/h    GEAR  %s    RPM  %04d    BODY  %d%%" % [vehicle.get_speed_kmh(), vehicle.get_gear_label(), roundi(vehicle.engine_rpm), roundi(vehicle.body_health)]
	if is_instance_valid(course) and is_instance_valid(course_label):
		course_label.text = course.get_course_name()

func _build_ui() -> void:
	var root := Control.new()
	root.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	root.mouse_filter = Control.MOUSE_FILTER_IGNORE
	add_child(root)

	var top_panel := PanelContainer.new()
	top_panel.position = Vector2(16, 14)
	top_panel.custom_minimum_size = Vector2(560, 76)
	top_panel.mouse_filter = Control.MOUSE_FILTER_IGNORE
	root.add_child(top_panel)
	var info := VBoxContainer.new()
	info.add_theme_constant_override("separation", 4)
	top_panel.add_child(info)
	status_label = Label.new()
	status_label.add_theme_font_size_override("font_size", 19)
	status_label.text = "SPEED 000 km/h"
	info.add_child(status_label)
	course_label = Label.new()
	course_label.add_theme_font_size_override("font_size", 15)
	info.add_child(course_label)

	var actions := HBoxContainer.new()
	actions.set_anchors_preset(Control.PRESET_TOP_RIGHT)
	actions.position = Vector2(-16, 14)
	actions.add_theme_constant_override("separation", 8)
	actions.mouse_filter = Control.MOUSE_FILTER_STOP
	root.add_child(actions)
	_add_button(actions, "CAMERA", _on_camera, Vector2(100, 48))
	_add_button(actions, "LIGHTS", _on_lights, Vector2(96, 48))
	_add_button(actions, "DAY/NIGHT", _on_day_night, Vector2(116, 48))
	pause_button = _add_button(actions, "PAUSE", _on_pause, Vector2(104, 48))
	_add_button(actions, "RESET", _on_reset_car, Vector2(104, 48))
	_add_button(actions, "MAP", _on_next_map, Vector2(92, 48))

func _add_button(parent: Control, caption: String, action: Callable, button_size: Vector2) -> Button:
	var button := Button.new()
	button.text = caption
	button.custom_minimum_size = button_size
	button.add_theme_font_size_override("font_size", 16)
	button.pressed.connect(action)
	parent.add_child(button)
	return button

func _on_camera() -> void:
	if not is_instance_valid(follow_camera):
		return
	camera_far = not camera_far
	if follow_camera.get("follow_distance") != null:
		follow_camera.set("follow_distance", 9.5 if camera_far else 5.5)
		follow_camera.set("follow_height", 4.5 if camera_far else 2.8)

func _on_pause() -> void:
	paused = not paused
	get_tree().paused = paused
	if is_instance_valid(pause_button):
		pause_button.text = "RESUME" if paused else "PAUSE"

func _on_next_map() -> void:
	if is_instance_valid(course):
		course.next_course()
	if is_instance_valid(vehicle):
		vehicle.reset_vehicle()

func _on_reset_car() -> void:
	if is_instance_valid(vehicle):
		vehicle.reset_vehicle()

func _on_lights() -> void:
	if is_instance_valid(vehicle_lights):
		vehicle_lights.visible = not vehicle_lights.visible

func _on_day_night() -> void:
	night_mode = not night_mode
	if is_instance_valid(sun):
		sun.light_energy = 0.22 if night_mode else 1.15
		sun.rotation = Vector3(-0.18 if night_mode else -0.82, -0.55, 0)
