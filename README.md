# Angel and the Freezing Memory

Jeu **Nintendo 3DS** (homebrew) en vraie 3D : aventure, combats et énigmes dans les années 1980, en pleine
Guerre froide, aux portes de Stalingrad. Histoire et personnages imaginés par **DidiKaria** (NounoursCorp),
dans le même univers que [Angel and The Life Broken](https://github.com/AngelGitHub17/AngelAndTheLifeBroken).

> Projet en cours de développement — **démo 0.10**, textes provisoires.

![Captures de la démo](conception/apercu.png)

![Personnages](conception/personnages/planche.png)

## Jouer

Il faut une 3DS ou 2DS avec un custom firmware (Luma3DS). Fichiers dans [**Releases**](../../releases).

- `.cia` : à installer avec FBI, le jeu apparaît dans le menu HOME ;
- `.3dsx` : à copier dans `/3ds/` sur la carte SD, puis à lancer avec le Homebrew Launcher.

Pas de son ? Menu Rosalina (L + Bas + SELECT), *Miscellaneous options*, *Dump DSP firmware*, puis relancer le jeu.

| Touche | Action |
|---|---|
| Pad circulaire | Bouger |
| L / R (ou stick C) | Tourner la caméra |
| B | Attaquer (jusqu'à 3 coups) |
| Y | Angel : pistolet. Elior : téléportation |
| X (maintenir) | Angel : cristal pour se soigner. Elior : bouclier |
| Croix gauche / droite | Changer de personnage |
| Croix haut | Changer la tenue d'Elior |
| A | Agir / Esquiver |
| START | Pause |
| SELECT | Titre : voir les personnages. En jeu : images par seconde |

Les actions sont aussi sur l'écran tactile. La partie se sauvegarde toute seule aux points de passage
(`sdmc:/3ds/AngelFreezingMemory/partie.sav`).

## Compiler

Prérequis : [devkitARM](https://devkitpro.org/) avec `3ds-dev`, Python 3 avec `numpy` et `pillow`.

```sh
make donnees        # génère modèles 3D, décor, musiques, bruitages, logo
make                # build/jeu.3dsx
cia/faire_cia.sh    # build/jeu.cia (makerom et bannertool nécessaires)
```

- `romfs/textes.txt` : tous les textes du jeu
- `outils/` : générateurs (modèles, sons, interface, portraits)
- `source/` : le jeu et son éclairage
- `conception/` : décisions, règles de l'histoire et fiches de personnages

Test automatique : `make SUF=_test DEF=-DAUTOTEST=4`, un robot joue la démo du début à la fin
(journal dans `sdmc:/angel_test.txt`).

Polices : Jersey 15 et Cinzel, licence SIL OFL (`gfx/licences/`).
