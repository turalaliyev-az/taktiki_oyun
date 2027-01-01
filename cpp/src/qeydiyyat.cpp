// GDExtension giriş nöqtəsi: siniflərin qeydiyyatı və kitabxana bağlananda keşlərin boşaldılması
#include "cedvel_sinagi.h"
#include "deste_ekran.h"
#include "dron.h"
#include "ekran_fx.h"
#include "esas.h"
#include "esger.h"
#include "gece.h"
#include "govde.h"
#include "gulle_sistemi.h"
#include "hava.h"
#include "hud.h"
#include "manee.h"
#include "muhit.h"
#include "oyuncu.h"
#include "plan.h"
#include "qumbara.h"
#include "ses.h"
#include "sinaq.h"
#include "topcu.h"
#include "tustu.h"
#include "xerite.h"
#include "xerite_ekran.h"
#include "yer_silah.h"

#include <godot_cpp/godot.hpp>

namespace {
void basla(ModuleInitializationLevel s) {
	if (s != MODULE_INITIALIZATION_LEVEL_SCENE) return;
	GDREGISTER_RUNTIME_CLASS(Ses);
	GDREGISTER_RUNTIME_CLASS(Muhit);
	GDREGISTER_RUNTIME_CLASS(Xerite);
	GDREGISTER_RUNTIME_CLASS(Lampa);
	GDREGISTER_RUNTIME_CLASS(Hava);
	GDREGISTER_RUNTIME_CLASS(Gece);
	GDREGISTER_RUNTIME_CLASS(Govde);
	GDREGISTER_RUNTIME_CLASS(YerSilah);
	GDREGISTER_RUNTIME_CLASS(Qumbara);
	GDREGISTER_RUNTIME_CLASS(GulleSistemi);
	GDREGISTER_RUNTIME_CLASS(ManeeStansiyasi);
	GDREGISTER_RUNTIME_CLASS(Dron);
	GDREGISTER_RUNTIME_CLASS(Tustu);
	GDREGISTER_RUNTIME_CLASS(EkranFx);
	GDREGISTER_RUNTIME_CLASS(Topcu);
	GDREGISTER_RUNTIME_CLASS(Esger);
	GDREGISTER_RUNTIME_CLASS(Oyuncu);
	GDREGISTER_RUNTIME_CLASS(Hud);
	GDREGISTER_RUNTIME_CLASS(XeriteEkran);
	GDREGISTER_RUNTIME_CLASS(DesteEkran);
	GDREGISTER_RUNTIME_CLASS(PlanOtagi);
	GDREGISTER_RUNTIME_CLASS(Esas);
	GDREGISTER_RUNTIME_CLASS(Sinaq);
	GDREGISTER_RUNTIME_CLASS(CedvelSinagi);
}
void son(ModuleInitializationLevel s) {
	if (s == MODULE_INITIALIZATION_LEVEL_SCENE) kesleri_bosalt();
}
} // namespace

extern "C" GDExtensionBool GDE_EXPORT taktiki_giris(GDExtensionInterfaceGetProcAddress al, GDExtensionClassLibraryPtr kitabxana, GDExtensionInitialization *r) {
	GDExtensionBinding::InitObject b(al, kitabxana, r);
	b.register_initializer(basla);
	b.register_terminator(son);
	b.set_minimum_library_initialization_level(MODULE_INITIALIZATION_LEVEL_SCENE);
	return b.init();
}
