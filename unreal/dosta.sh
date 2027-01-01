#!/bin/bash
# Dosta göndəriləcək arxiv: buraxilis/Linux-dan buraxilis/Taktiki-Linux.tar.gz. Əvvəlcə: ./paketle.sh Shipping
D=/media/tural/D/UnrealLayihe; A=$D/buraxilis/Taktiki-Linux.tar.gz
[ -x "$D/buraxilis/Linux/Taktiki.sh" ] && [ -x "$D/buraxilis/Linux/alet/cloudflared" ] || { echo "Paket hazır deyil: ./paketle.sh Shipping"; exit 1; }
Z=gzip; command -v pigz > /dev/null && Z=pigz
tar -C "$D/buraxilis" --exclude='*/Saved' --exclude='Manifest_*' --exclude='*.debug' --exclude='*.sym' --transform 's,^Linux,Taktiki,' -I "$Z -3" -cf "$A" Linux && ls -lh "$A" && (cd "$D/buraxilis" && sha256sum Taktiki-Linux.tar.gz | tee Taktiki-Linux.tar.gz.sha256)
