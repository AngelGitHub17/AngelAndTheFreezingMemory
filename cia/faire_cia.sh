#!/bin/bash
# Après « make », fabrique ce que NounoursStore attend (makerom et bannertool nécessaires) :
#   cia/faire_cia.sh base   le jeu complet      -> build/AngelAndTheFreezingMemory-X.Y.cia et base-X.Y.json (à garder dans le dépôt)
#   cia/faire_cia.sh maj    une mise à jour     -> build/AngelAndTheFreezingMemory-X.Y-maj.cia (seulement ce qui a changé)
# La version X.Y est celle de la ligne VERSION du Makefile.
set -e
cd "$(dirname "$0")/.."; GENRE=${1:?base ou maj}; V=$(sed -n 's/^VERSION:=//p' Makefile); O=${OUTILS:-/home/claude/outils3ds}
MK=$(command -v makerom || echo $O/Project_CTR-master/makerom/bin/makerom); BT=$(command -v bannertool || echo $O/bannertool)
python3 - <<'P'
import numpy as np,wave
a=np.fromfile('romfs/scene.raw','<i2').reshape(-1,2)[:int(22050*2.9)].astype(float); n=len(a); a*=np.minimum(1,(n-np.arange(n))/9000)[:,None]
w=wave.open('build/banniere.wav','wb'); w.setnchannels(2); w.setsampwidth(2); w.setframerate(22050); w.writeframes(a.astype('<i2').tobytes())
P
# bannière fixe : l'animée (outils/banniere3d.py, corrigée depuis la 0.13) attend un essai sur une vraie console
$BT makebanner -i cia/banniere.png -a build/banniere.wav -o build/banniere.bnr
$BT makesmdh -s "Angel and the Freezing Memory" -l "Angel and the Freezing Memory - Démo $V" -p "DidiKaria - NounoursCorp" -i gfx/icon.png -f visible,allow3d -o build/icone.icn
MAKEROM=$MK python3 outils/paquet3ds.py $GENRE $V paquet.json
