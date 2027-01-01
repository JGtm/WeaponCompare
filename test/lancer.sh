#!/bin/sh
# Builds, then runs the seven sets of checks at the same time, each in its own folder (log and settings are written next to the plugin).
cd "$(dirname "$0")" || exit 1
cmd //c ".\\essai.bat construire" > construire.txt 2>&1 || { grep -iE "error|warning" construire.txt; exit 1; }
grep -iE "warning" construire.txt
for k in armes armes-sans-noms fiche voitures miennes visee sans; do
  mkdir -p "sortie/$k"; cp ../src/weapon_compare.asi xinput1_4.dll essai_armes.exe "sortie/$k/"
  ( cd "sortie/$k" && case $k in armes) ./essai_armes.exe weapon_compare.asi xinput1_4.dll;; armes-sans-noms) SANS_NOMS=1 ./essai_armes.exe weapon_compare.asi xinput1_4.dll;; *) ./essai_armes.exe weapon_compare.asi xinput1_4.dll $k;; esac > resultat.txt 2>&1 ) &
done; wait
for k in armes armes-sans-noms fiche voitures miennes visee sans; do echo "$k : $(tail -1 sortie/$k/resultat.txt)"; grep ECHEC sortie/$k/resultat.txt; done; true
