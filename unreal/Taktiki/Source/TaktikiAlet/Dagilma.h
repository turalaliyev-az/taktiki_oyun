#pragma once
#include "MeshQur.h"

namespace Hazirliq::Xr {
/// Bütöv evin hissələrindən zədəli və ya uçmuş halını qurur. X mərkəzi sıfırda yığılmış ev olmalıdır.
/// Nov: 0 +x tərəfi dağılıb, 1 -x tərəfi dağılıb, 2 tam uçub
void Dagit(const FMeshQur &X, FMeshQur &Q, int32 Nov, int32 Toxum);
}
