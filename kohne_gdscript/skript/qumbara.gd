class_name Qumbara
extends RigidBody3D
## Hücum qumbarası: 0.40 kq, 180 q partlayıcı (≈0.24 kq TNT), 4 saniyəlik gecikmə, təxminən 1500 xırda polad qəlpə.
var oyun: Node; var sahib: Node; var t := 4.0
static func at(o: Node, s: Node, p: Vector3, v: Vector3) -> Qumbara:
	var q := Qumbara.new(); q.oyun = o; q.sahib = s; o.add_child(q); q.process_mode = Node.PROCESS_MODE_PAUSABLE; q.global_position = p; q.linear_velocity = v; q.angular_velocity = Vector3(randf_range(-9, 9), 3, randf_range(-9, 9)); if s == o.oyuncu: Ses.ui("klik", -8)
	return q
func _init() -> void:
	add_to_group("qumbara"); mass = .40; collision_layer = 8; collision_mask = 1; continuous_cd = true; var c := CollisionShape3D.new(); var sp := SphereShape3D.new(); sp.radius = .032; c.shape = sp; add_child(c)
	var pm := PhysicsMaterial.new(); pm.bounce = .28; pm.friction = .8; physics_material_override = pm; angular_damp = 2.5; linear_damp = .05
	var m := Govde.reng("qumbara", Color(.10, .12, .06), .55); var g := Govde.reng("silah_q", Color(.25, .25, .24), .4)
	for x in [[SphereMesh.new(), Vector3.ZERO, m], [CylinderMesh.new(), Vector3(0, .036, 0), g], [BoxMesh.new(), Vector3(.017, .012, 0), g]]:
		var mi := MeshInstance3D.new(); mi.mesh = x[0]; mi.position = x[1]; mi.material_override = x[2]; add_child(mi)
		if x[0] is SphereMesh: x[0].radius = .032; x[0].height = .064
		elif x[0] is CylinderMesh: x[0].top_radius = .009; x[0].bottom_radius = .011; x[0].height = .02
		else: x[0].size = Vector3(.004, .055, .013); mi.rotation.z = -.35
func _physics_process(dt: float) -> void:
	t -= dt; if t <= 0: oyun.topcu.partlat(global_position + Vector3(0, .05, 0), .24, .20, 1500); queue_free()
