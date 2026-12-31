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
var menu_layer: Control
var menu_panel: PanelContainer
var menu_title: Label
var menu_page := "main"
var selected_paint := 0
var paint_colors := [
	Color(0.055, 0.22, 0.72, 1),
	Color(0.72, 0.075, 0.045, 1),
	Color(0.08, 0.42, 0.24, 1),
	Color(0.72, 0.68, 0.52, 1)
]

func _ready() -> void:
	process_mode = Node.PROCESS_MODE_ALWAYS
	vehicle = get_node_or_null(vehicle_path) as CRVehicle
	course = get_node_or_null(course_path) as CRCourseBuilder
	follow_camera = get_node_or_null(camera_path) as Camera3D
	vehicle_lights = get_node_or_null(lights_path) as Node3D
	sun = get_node_or_null(sun_path) as DirectionalLight3D
	_build_ui()
	_show_menu("main")
	get_tree().paused = true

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
	_add_button(actions, "MENU", _on_menu, Vector2(92, 48))
	_add_button(actions, "CAMERA", _on_camera, Vector2(100, 48))
	_add_button(actions, "LIGHTS", _on_lights, Vector2(96, 48))
	_add_button(actions, "DAY/NIGHT", _on_day_night, Vector2(116, 48))
	pause_button = _add_button(actions, "PAUSE", _on_pause, Vector2(104, 48))
	_add_button(actions, "RESET", _on_reset_car, Vector2(104, 48))
	_add_button(actions, "MAP", _on_next_map, Vector2(92, 48))
	_build_menu_layer(root)

func _build_menu_layer(root: Control) -> void:
	menu_layer = Control.new()
	menu_layer.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	menu_layer.mouse_filter = Control.MOUSE_FILTER_STOP
	root.add_child(menu_layer)
	var shade := ColorRect.new()
	shade.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	shade.color = Color(0.015, 0.025, 0.045, 0.82)
	shade.mouse_filter = Control.MOUSE_FILTER_STOP
	menu_layer.add_child(shade)
	menu_panel = PanelContainer.new()
	menu_panel.set_anchors_preset(Control.PRESET_CENTER)
	menu_panel.position = Vector2(-230, -250)
	menu_panel.custom_minimum_size = Vector2(460, 500)
	menu_layer.add_child(menu_panel)
	var content := VBoxContainer.new()
	content.add_theme_constant_override("separation", 12)
	menu_panel.add_child(content)
	menu_title = Label.new()
	menu_title.text = "CRASH REALITY"
	menu_title.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	menu_title.add_theme_font_size_override("font_size", 30)
	content.add_child(menu_title)
	_add_menu_button(content, "START DRIVING", _start_game)
	_add_menu_button(content, "GARAGE", func(): _show_menu("garage"))
	_add_menu_button(content, "CONTROL EDITOR", func(): _show_menu("controls"))
	_add_menu_button(content, "SETTINGS", func(): _show_menu("settings"))
	_add_menu_button(content, "BACK TO GAME", _close_menu)

func _add_menu_button(parent: Control, caption: String, action: Callable) -> Button:
	var button := Button.new()
	button.text = caption
	button.custom_minimum_size = Vector2(0, 54)
	button.add_theme_font_size_override("font_size", 19)
	button.pressed.connect(action)
	parent.add_child(button)
	return button

func _show_menu(page: String) -> void:
	menu_page = page
	for child in menu_panel.get_children():
		child.queue_free()
	var content := VBoxContainer.new()
	content.add_theme_constant_override("separation", 12)
	menu_panel.add_child(content)
	menu_title = Label.new()
	menu_title.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	menu_title.add_theme_font_size_override("font_size", 28)
	content.add_child(menu_title)
	match page:
		"main":
			menu_title.text = "CRASH REALITY"
			_add_menu_button(content, "START DRIVING", _start_game)
			_add_menu_button(content, "GARAGE", func(): _show_menu("garage"))
			_add_menu_button(content, "CONTROL EDITOR", func(): _show_menu("controls"))
			_add_menu_button(content, "SETTINGS", func(): _show_menu("settings"))
		"garage":
			menu_title.text = "GARAGE  /  PAINT"
			_add_menu_button(content, "BLUE", func(): _set_paint(0))
			_add_menu_button(content, "RED", func(): _set_paint(1))
			_add_menu_button(content, "GREEN", func(): _set_paint(2))
			_add_menu_button(content, "SAND", func(): _set_paint(3))
			_add_menu_button(content, "BACK", func(): _show_menu("main"))
		"controls":
			menu_title.text = "CONTROL EDITOR"
			var info := Label.new()
			info.text = "Touch controls: steer on the left,\nBRAKE bottom-right, GAS far-right.\nA drag-and-drop layout editor is not yet wired."
			info.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
			info.add_theme_font_size_override("font_size", 17)
			content.add_child(info)
			_add_menu_button(content, "BACK", func(): _show_menu("main"))
		"settings":
			menu_title.text = "SETTINGS"
			_add_menu_button(content, "TOGGLE HEADLIGHTS", _on_lights)
			_add_menu_button(content, "TOGGLE DAY / NIGHT", _on_day_night)
			_add_menu_button(content, "BACK", func(): _show_menu("main"))
	if page == "main":
		_add_menu_button(content, "BACK TO GAME", _close_menu)

func _set_paint(index: int) -> void:
	selected_paint = clampi(index, 0, paint_colors.size() - 1)
	if not is_instance_valid(vehicle):
		return
	var material := StandardMaterial3D.new()
	material.albedo_color = paint_colors[selected_paint]
	material.metallic = 0.48
	material.roughness = 0.28
	for node_name in ["BodyMesh", "Hood", "Cabin", "Roof", "Trunk", "LeftDoor", "RightDoor"]:
		var mesh_node := vehicle.get_node_or_null(node_name) as MeshInstance3D
		if is_instance_valid(mesh_node):
			mesh_node.material_override = material

func _close_menu() -> void:
	menu_layer.visible = false
	paused = false
	get_tree().paused = false
	if is_instance_valid(pause_button):
		pause_button.text = "PAUSE"

func _start_game() -> void:
	_close_menu()
	if is_instance_valid(vehicle):
		vehicle.reset_vehicle()

func _add_button(parent: Control, caption: String, action: Callable, button_size: Vector2) -> Button:
	var button := Button.new()
	button.text = caption
	button.custom_minimum_size = button_size
	button.add_theme_font_size_override("font_size", 16)
	button.pressed.connect(action)
	parent.add_child(button)
	return button

func _on_menu() -> void:
	_show_menu("main")
	menu_layer.visible = true
	paused = true
	get_tree().paused = true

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
