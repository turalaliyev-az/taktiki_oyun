#!/bin/bash
# Şəbəkə sınağının əsas sətirlərini göstərir (bitənə və ya $1 saniyəyə qədər gözləyir)
cd /media/tural/D/UnrealLayihe/log
for i in $(seq ${1:-0}); do grep -aq "^SERVER\|Fatal error\|CommonUnixCrash" cut_*.log 2>/dev/null && break; sleep 1; done
for F in server musteri; do echo "== $F"; grep -aE "ŞƏBƏKƏ|YAZI|SƏS |SINAQ|Fatal|Assertion|QOŞULUR|KEÇİD|qoşuldu|İLİŞDİ|ensure|XƏBƏR|^SERVER|^MUSTERI" cut_$F.log 2>/dev/null | cut -c26-370 | tail -${2:-14}; done
