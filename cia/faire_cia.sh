#!/bin/bash
# Après « make », fabrique ce que NounoursStore attend (makerom et bannertool nécessaires) :
#   cia/faire_cia.sh base   le jeu complet      -> build/AngelAndTheFreezingMemory-X.Y.cia et base-X.Y.json (à garder dans le dépôt)
#   cia/faire_cia.sh maj    une mise à jour     -> build/AngelAndTheFreezingMemory-X.Y-maj.cia (seulement ce qui a changé)
# La version X.Y est celle de la ligne VERSION du Makefile.
set -e
cd "$(dirname "$0")/.."; GENRE=${1:?base ou maj}; V=$(sed -n 's/^VERSION:=//p' Makefile); O=${OUTILS:-/home/claude/outils3ds}
MK=$(command -v makerom || echo $O/Project_CTR-master/makerom/bin/makerom); BT=$(command -v bannertool || echo $O/bannertool)
# le programme doit être plus récent que les sources et porter le bon numéro, sinon on emballerait une ancienne version
[ build/jeu.elf -nt source/main.c ] && grep -aqF " $V" build/jeu.elf || { echo "build/jeu.elf n'est pas à jour pour $V : lance make d'abord"; exit 1; }
python3 - <<'P'
import numpy as np,wave
a=np.fromfile('romfs/scene.raw','<i2').reshape(-1,2)[:int(22050*2.9)].astype(float); n=len(a); a*=np.minimum(1,(n-np.arange(n))/9000)[:,None]
w=wave.open('build/banniere.wav','wb'); w.setnchannels(2); w.setsampwidth(2); w.setframerate(22050); w.writeframes(a.astype('<i2').tobytes())
P
# la bannière animée, relue par un contrôle qui arrête tout si elle risque de faire planter le menu HOME
BANNERTOOL=$BT python3 outils/banniere3d.py || exit 1
python3 outils/verifie_banniere.py build/banniere.cgfx || exit 1
$BT makebanner -ci build/banniere.cgfx -a build/banniere.wav -o build/banniere.bnr
$BT makesmdh -s "Angel and the Freezing Memory" -l "Angel and the Freezing Memory - Démo $V" -p "DidiKaria - NounoursCorp" -i gfx/icon.png -f visible,allow3d -o build/icone.icn
MAKEROM=$MK python3 outils/paquet3ds.py $GENRE $V paquet.json
