extends CanvasLayer
class_name CRGameHUD

@export var vehicle_path: NodePath
@export var course_path: NodePath

var vehicle: CRVehicle
var course: CRCourseBuilder
var status_label: Label
var course_label: Label

func _ready() -> void:
	vehicle = get_node_or_null(vehicle_path) as CRVehicle
	course = get_node_or_null(course_path) as CRCourseBuilder
	_build_ui()

func _process(_delta: float) -> void:
	if is_instance_valid(vehicle) and is_instance_valid(status_label):
		status_label.text = "SPEED  %03d km/h     GEAR  %s     RPM  %04d     BODY  %d%%     IMPACTS  %d" % [vehicle.get_speed_kmh(), vehicle.get_gear_label(), roundi(vehicle.engine_rpm), roundi(vehicle.body_health), vehicle.impact_events]
	if is_instance_valid(course) and is_instance_valid(course_label):
		course_label.text = course.get_course_name()

func _build_ui() -> void:
	var root := Control.new()
	root.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	root.mouse_filter = Control.MOUSE_FILTER_IGNORE
	add_child(root)
	status_label = Label.new()
	status_label.position = Vector2(22, 18)
	status_label.add_theme_font_size_override("font_size", 24)
	status_label.add_theme_color_override("font_color", Color(1,1,1))
	root.add_child(status_label)
	course_label = Label.new()
	course_label.position = Vector2(22, 52)
	course_label.add_theme_font_size_override("font_size", 18)
	course_label.add_theme_color_override("font_color", Color(0.85,0.9,1))
	root.add_child(course_label)
	var next_button := Button.new()
	next_button.text = "NEXT MAP"
	next_button.position = Vector2(-158, 18)
	next_button.size = Vector2(138, 46)
	next_button.anchor_left = 1.0
	next_button.anchor_right = 1.0
	next_button.pressed.connect(_on_next_map)
	root.add_child(next_button)
	var reset_button := Button.new()
	reset_button.text = "RESET CAR"
	reset_button.position = Vector2(-158, 72)
	reset_button.size = Vector2(138, 46)
	reset_button.anchor_left = 1.0
	reset_button.anchor_right = 1.0
	reset_button.pressed.connect(_on_reset_car)
	root.add_child(reset_button)

func _on_next_map() -> void:
	if is_instance_valid(course):
		course.next_course()
	if is_instance_valid(vehicle):
		vehicle.reset_vehicle()

func _on_reset_car() -> void:
	if is_instance_valid(vehicle):
		vehicle.reset_vehicle()
