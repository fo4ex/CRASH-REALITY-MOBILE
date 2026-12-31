extends Control
class_name CRTouchControls

@export var vehicle_path: NodePath
var vehicle: CRVehicle
var _steer := 0.0
var _throttle := 0.0
var _brake := false
var _touches: Dictionary = {}

func _ready() -> void:
	vehicle = get_node_or_null(vehicle_path) as CRVehicle
	set_process_input(true)

func _input(event: InputEvent) -> void:
	if event is InputEventScreenTouch:
		if event.pressed:
			_touches[event.index] = event.position
		else:
			_touches.erase(event.index)
		_rebuild_controls()
	elif event is InputEventScreenDrag:
		if _touches.has(event.index):
			_touches[event.index] = event.position
			_rebuild_controls()
	elif event is InputEventMouseButton and event.button_index == MOUSE_BUTTON_LEFT:
		if event.pressed:
			_touches[-1] = event.position
		else:
			_touches.erase(-1)
		_rebuild_controls()
	elif event is InputEventMouseMotion and _touches.has(-1):
		_touches[-1] = event.position
		_rebuild_controls()

func _rebuild_controls() -> void:
	_steer = 0.0
	_throttle = 0.0
	_brake = false
	var screen := get_viewport_rect().size
	var brake_rect := Rect2(screen.x * 0.61, screen.y * 0.68, screen.x * 0.13, screen.y * 0.23)
	var gas_rect := Rect2(screen.x * 0.78, screen.y * 0.62, screen.x * 0.16, screen.y * 0.29)
	for p in _touches.values():
		if p.x < screen.x * 0.42 and p.y > screen.y * 0.52:
			_steer = clampf((p.x / (screen.x * 0.42) - 0.5) * 2.0, -1.0, 1.0)
		elif gas_rect.has_point(p):
			_throttle = 1.0
		elif brake_rect.has_point(p):
			_brake = true
	if is_instance_valid(vehicle):
		vehicle.set_controls(_throttle, _steer, _brake)
	queue_redraw()

func _draw() -> void:
	var s := get_viewport_rect().size
	var font := ThemeDB.fallback_font
	draw_circle(Vector2(s.x * 0.2, s.y * 0.78), 58.0, Color(0.04,0.07,0.11,0.52))
	draw_circle(Vector2(s.x * 0.2 + _steer * 32.0, s.y * 0.78), 25.0, Color(0.72,0.84,1.0,0.82))
	draw_string(font, Vector2(s.x * 0.2 - 27.0, s.y * 0.78 + 5.0), "STEER", HORIZONTAL_ALIGNMENT_LEFT, -1, 13, Color.WHITE)
	var brake_rect := Rect2(s.x * 0.61, s.y * 0.68, s.x * 0.13, s.y * 0.23)
	var gas_rect := Rect2(s.x * 0.78, s.y * 0.62, s.x * 0.16, s.y * 0.29)
	draw_rect(brake_rect, Color(0.65,0.12,0.08,0.52), true)
	draw_rect(gas_rect, Color(0.08,0.48,0.19,0.52), true)
	draw_rect(brake_rect, Color(1.0,0.65,0.55,0.8), false, 2.0)
	draw_rect(gas_rect, Color(0.55,1.0,0.65,0.8), false, 2.0)
	draw_string(font, brake_rect.position + Vector2(10.0, brake_rect.size.y * 0.56), "BRAKE", HORIZONTAL_ALIGNMENT_LEFT, -1, 15, Color.WHITE)
	draw_string(font, gas_rect.position + Vector2(18.0, gas_rect.size.y * 0.56), "GAS", HORIZONTAL_ALIGNMENT_LEFT, -1, 15, Color.WHITE)
