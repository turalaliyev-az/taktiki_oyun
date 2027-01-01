#!/bin/bash
# Arxa plandakı iş bitənə qədər gözləyir: ./gozle.sh <sinaq|paralel|cut> [saniyə]
for I in $(seq ${2:-120}); do systemctl --user is-active -q $1 || break; sleep 1; done
case $1 in sinaq) cat /media/tural/D/UnrealLayihe/log/ardicil.log;; paralel) cat /media/tural/D/UnrealLayihe/log/paralel.log;; esac
