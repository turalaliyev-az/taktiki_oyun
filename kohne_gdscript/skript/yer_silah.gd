class_name YerSilah
extends RigidBody3D
## Yerə düşmüş silah: real çəki, içindəki patron və ehtiyat daraqlarla birlikdə götürülə bilər.
var ad := ""; var daraq := {n=0, nov=""}; var ehtiyat: Array = []; var hisse := {}
func _init(a: String, sahib: Node = null) -> void:
	ad = a; var S: Dictionary = SilahModel.S[a]; mass = S.kutle; collision_layer = 8; collision_mask = 1; continuous_cd = true; add_to_group("yer_silah")
	hisse = SilahModel.yarat(self, a); daraq = {n=S.daraq, nov=S.patron}
	var uz: float = S.but - hisse.agiz.z; var cs := CollisionShape3D.new(); var b := BoxShape3D.new(); b.size = Vector3(.05, .10, uz); cs.shape = b; cs.position = Vector3(0, -.01, (S.but + hisse.agiz.z) * .5); add_child(cs)
	var c2 := CollisionShape3D.new(); var b2 := BoxShape3D.new(); b2.size = Vector3(.04, .15, .08); c2.shape = b2; c2.position = Vector3(0, -.12, .05); add_child(c2)
	if sahib and sahib.get("silah") == a and "daraq" in sahib and sahib is Esger: daraq.n = maxi(sahib.daraq, 0); for i in clampi(sahib.ehtiyat, 0, 6): ehtiyat.append({n=S.daraq, nov=S.patron})
	var pm := PhysicsMaterial.new(); pm.friction = .8; pm.bounce = .1; physics_material_override = pm; angular_damp = 1.5
