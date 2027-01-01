#pragma once
#include "Umumi.h"

class UWorld;
class AActor;

/// Səslər: hər adın bir neçə variantı təsadüfi seçilir, məsafə gecikməsi (340 m/s) və divar arxası boğulma var.
namespace Ses {
extern TAKTIKI_API double Ana; ///< ümumi səs gücü 0..1
extern TAKTIKI_API TWeakObjectPtr<const AActor> Qulaq; ///< verilibsə: səslər kameradan yox, bu aktorun yerindən eşidilir (dronu idarə edəndə pilot öz yerindədir)
TAKTIKI_API FVector Dinleyici(const UWorld *W); ///< sm
/// P: sm, Db: səs gücü, Vahid: səsin tam eşidildiyi məsafə (m)
TAKTIKI_API void Cal(const UObject *Kim, const TCHAR *Ad, const FVector &P, double Db = 0, double Vahid = 5, double Tz = 1);
TAKTIKI_API void Ui(const UObject *Kim, const TCHAR *Ad, double Db = 0, double Tz = 1);
/// Atəş: yaxın, orta və uzaq qatlar
TAKTIKI_API void Ates(const UObject *Kim, const FVector &P, bool bOz, const TCHAR *Silah = TEXT("5_56"), double Tz = 1, double Db = 0);
TAKTIKI_API void Partlayis(const UObject *Kim, const FVector &P, double Db);
extern TAKTIKI_API double Kar; ///< müvəqqəti karlıq 0..1
}
