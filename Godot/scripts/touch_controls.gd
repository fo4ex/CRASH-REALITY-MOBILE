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
	for p in _touches.values():
		if p.x < screen.x * 0.42:
			_steer = clampf((p.x / (screen.x * 0.42) - 0.5) * 2.0, -1.0, 1.0)
		elif p.y > screen.y * 0.52:
			if p.x > screen.x * 0.78:
				_throttle = 1.0
			else:
				_brake = true
	if is_instance_valid(vehicle):
		vehicle.set_controls(_throttle, _steer, _brake)
	queue_redraw()

func _draw() -> void:
	var s := get_viewport_rect().size
	draw_circle(Vector2(s.x * 0.2, s.y * 0.78), 54.0, Color(0.12,0.12,0.12,0.38))
	draw_circle(Vector2(s.x * 0.2 + _steer * 32.0, s.y * 0.78), 23.0, Color(0.85,0.9,1.0,0.65))
	draw_rect(Rect2(s.x * 0.78, s.y * 0.66, s.x * 0.16, s.y * 0.25), Color(0.1,0.75,0.3,0.25), true)
	draw_rect(Rect2(s.x * 0.61, s.y * 0.72, s.x * 0.12, s.y * 0.19), Color(0.9,0.2,0.1,0.25), true)
