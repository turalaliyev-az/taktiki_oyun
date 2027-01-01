#include "yer_silah.h"

#include "esger.h"

YerSilah *YerSilah::yarat(const String &a, Canli *sahib) {
	YerSilah *y = memnew(YerSilah);
	const Silah &S = SilahModel::S(a);
	y->ad = a;
	y->set_mass(S.kutle);
	y->set_collision_layer(8);
	y->set_collision_mask(1);
	y->set_use_continuous_collision_detection(true);
	y->add_to_group(SN("yer_silah"));
	y->hisse = SilahModel::yarat(y, a);
	y->daraq = { S.daraq, S.patron };
	const double az = y->hisse.agiz.z;
	forma_qoy(y, qutu_forma(V(.05, .10, S.but - az)), V(0, -.01, (S.but + az) * .5));
	forma_qoy(y, qutu_forma(V(.04, .15, .08)), V(0, -.12, .05));
	Esger *e = sahib ? Object::cast_to<Esger>(sahib->dugum) : nullptr;
	if (e && e->silah == a) {
		y->daraq.n = int(maxi(e->daraq, 0));
		y->ehtiyat.assign(clampi(e->ehtiyat, 0, 6), Daraq{ S.daraq, S.patron });
	}
	y->set_physics_material_override(fiz_mat(.8, .1));
	y->set_angular_damp(1.5);
	return y;
}
