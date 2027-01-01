#!/bin/bash
# Layihənin son halını GitHub-a göndərir. İstifadə: ./github.sh "nə dəyişdi"
# Oyun iki diskdədir (unreal qovluğu D-yə keçiddir), ona görə fayllar əvvəlcə D-dəki nüsxədə toplanır.
set -e; K=$(dirname "$(readlink -f "$0")"); D=/media/tural/D/TaktikiGit
U=182138696+turalaliyev-az@users.noreply.github.com # GitHub-ın gizli ünvanı, əsl e-poçt görünmür
if [ ! -d "$D/.git" ]; then
	git init -q -b main "$D"; cd "$D"
	git remote add origin git@github.com:turalaliyev-az/taktiki_oyun.git
	git config user.name turalaliyev-az; git config user.email "$U"; git config core.fileMode false
	git fetch -q origin && git rev-parse -q --verify origin/main > /dev/null && git reset -q origin/main || true
fi
rsync -rt --delete --filter=':- .gitignore' --exclude=/.git --exclude=/unreal "$K/" "$D/"
rsync -rt --delete --filter=':- .gitignore' "$K/unreal/" "$D/unreal/"
cd "$D"; [ "$1" = topla ] && exit
B=$(find . -path ./.git -prune -o -type f -size +95M -print); [ -z "$B" ] || { echo "GitHub 100 MB-dan böyük faylı qəbul etmir:"; echo "$B"; exit 1; }
git add -A; git ls-files -z '*.sh' | xargs -0 git update-index --chmod=+x
git diff --cached --quiet || git commit -q -m "${1:-Yenilənmə}"
git push -u origin main
