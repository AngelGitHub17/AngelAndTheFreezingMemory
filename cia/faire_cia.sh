#!/bin/bash
# Après « make » : fabrique le .cia (makerom et bannertool nécessaires)
cd "$(dirname "$0")/.."; O=${OUTILS:-/home/claude/outils3ds}
MK=$(command -v makerom || echo $O/Project_CTR-master/makerom/bin/makerom); BT=$(command -v bannertool || echo $O/bannertool)
python3 - <<'P'
import numpy as np,wave
a=np.fromfile('romfs/scene.raw','<i2').reshape(-1,2)[:int(22050*2.9)].astype(float); n=len(a); a*=np.minimum(1,(n-np.arange(n))/9000)[:,None]
w=wave.open('build/banniere.wav','wb'); w.setnchannels(2); w.setsampwidth(2); w.setframerate(22050); w.writeframes(a.astype('<i2').tobytes())
P
$BT makebanner -i cia/banniere.png -a build/banniere.wav -o build/banniere.bnr
$BT makesmdh -s "Angel and the Freezing Memory" -l "Angel and the Freezing Memory - Démo 0.10" -p "DidiKaria - NounoursCorp" -i gfx/icon.png -f visible,allow3d -o build/icone.icn
$MK -f cia -target t -exefslogo -o build/jeu.cia -elf build/jeu.elf -rsf cia/jeu.rsf -icon build/icone.icn -banner build/banniere.bnr
