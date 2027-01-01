#!/bin/bash
# Yığır və yalnız nəticəni, xətaları göstərir
D=/media/tural/D/UnrealLayihe
"$D/yig.sh" "${1:-Editor}" > "$D/log/yig.log" 2>&1
grep -E "error:|Layihe.*warning:|Result:|Total time|undefined symbol" "$D/log/yig.log" | cut -c1-260 | head -30
