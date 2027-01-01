#pragma once
#include "umumi.h"

/// Ballistika və deşmənin real istinad qiymətləri ilə tutuşdurulması (test/cedvel.tscn). Xəritə yüklənmir, səhv olsa çıxış kodu 1-dir.
class CedvelSinagi : public Node {
	GDCLASS(CedvelSinagi, Node)

public:
	void _ready() override;

protected:
	static void _bind_methods() {}

private:
	int sehv = 0;
	void yoxla(const String &ad, double deyer, double ist, double tol);
};
