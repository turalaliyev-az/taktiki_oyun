#pragma once
#include "beden.h"

struct Gulle;
class Govde;
class Esger;

/// Güllənin, partlayışın və süni intellektin hədəf kimi gördüyü hər şey: əsgər, oyunçu, dron.
class Canli {
public:
	Node3D *dugum = nullptr; ///< eyni obyektin səhnədəki düyünü
	int teref = 0;           ///< 0 = bizimkilər, 1 = düşmən
	String ad;
	Beden beden;
	Govde *govde = nullptr;

	virtual ~Canli() = default;
	virtual bool canli() = 0;
	virtual Vector3 goz() = 0;
	virtual Vector3 merkez() = 0;
	virtual double sahe() = 0; ///< qəlpəyə açıq sahə, m²
	virtual Vector3 suret() = 0;
	/// Silahın istədiyi dünya bucağı (yoxdursa gövdənin öz bucağı)
	virtual double baxis_al(double gyaw) { return gyaw; }

	virtual void bastir(double) {}
	virtual void dalga(double /*kpa*/, const Vector3 & /*p*/) {}
	virtual void zirehe(double /*enerji*/, const Gulle & /*b*/) {}
	virtual void vuruldu(const Gulle & /*b*/, int /*zona*/, const Vector3 & /*impuls*/, const Vector3 & /*p*/) {}

	virtual Esger *esger() { return nullptr; }

	Vector3 yer() const { return dugum->get_global_position(); }
	uint64_t id() const { return kimlik(dugum); }
};
/// Kimlikdən canlı obyekt (məhv olubsa nullptr)
Canli *canli_tap(uint64_t id);
