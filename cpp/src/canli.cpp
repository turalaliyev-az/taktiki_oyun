#include "canli.h"

#include "dron.h"
#include "esger.h"
#include "oyuncu.h"

Canli *canli_tap(uint64_t id) {
	Object *o = id ? ObjectDB::get_instance(id) : nullptr;
	if (!o) return nullptr;
	if (Esger *e = Object::cast_to<Esger>(o)) return e;
	if (Oyuncu *p = Object::cast_to<Oyuncu>(o)) return p;
	return Object::cast_to<Dron>(o);
}
