extends Node2D
var voice := KantiSay.new()
var mouth := 0.0

func _ready() -> void:
	add_child(voice)
	voice.loudness.connect(func(v): mouth = v; queue_redraw())
	voice.speak("Welcome back, captain. The lighthouse is straight ahead.")

func _draw() -> void:
	var center := get_viewport_rect().size / 2
	draw_circle(center, 110, Color("ffbd66"))
	for x in [-35, 35]:
		draw_circle(center + Vector2(x,-25), 9, Color("242136"))
	draw_rect(Rect2(center + Vector2(-25,22), Vector2(50, 4+42*mouth)), Color("242136"))
