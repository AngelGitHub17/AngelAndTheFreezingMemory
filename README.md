# Angel and the Freezing Memory

Jeu **Nintendo 3DS** (homebrew) en vraie 3D : aventure, combats et énigmes dans les années 1980, en pleine
Guerre froide, aux portes de Stalingrad. Histoire et personnages imaginés par **DidiKaria** (NounoursCorp),
dans le même univers que [Angel and The Life Broken](https://github.com/AngelGitHub17/AngelAndTheLifeBroken).

> Projet en cours de développement — **démo 0.11**, textes provisoires.

![Captures de la démo](conception/apercu.png)

![Personnages](conception/personnages/planche.png)

## Jouer

Il faut une 3DS ou 2DS avec un custom firmware (Luma3DS). Fichiers dans [**Releases**](../../releases).

- `.cia` : à installer avec FBI ou NounoursStore, le jeu apparaît dans le menu HOME ;
- `-maj.cia` : une mise à jour, seulement si le jeu complet est déjà installé (la sauvegarde est gardée) ;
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
cia/faire_cia.sh base   # le jeu complet, ou « maj » pour une mise à jour (makerom et bannertool nécessaires)
```

### Publier une version

Le jeu suit les mises à jour natives de la 3DS, distribuées par NounoursStore
([mode d'emploi et outils](https://nounourscorp.fr/store3ds/outils-maj-3ds.zip)).

1. Changer `VERSION` dans le `Makefile` (par exemple `0.12`), puis `make`.
2. `cia/faire_cia.sh maj` : crée `AngelAndTheFreezingMemory-0.12-maj.cia`, avec seulement ce qui a changé depuis le dernier jeu complet.
   Si elle dépasse la moitié du jeu, faire plutôt `cia/faire_cia.sh base`.
3. Créer la release `v0.12` et y joindre le fichier **sans changer son nom**. La boutique la trouve toute seule.

- Garder tous les `base-*.json` dans le dépôt, et ne jamais changer `UniqueId` dans `cia/jeu.rsf`.
- Dans le code, ouvrir les données avec `majOuvrir` ou `majChemin` (`source/maj.h`), jamais avec `romfs:/`.

### Le dépôt

- `romfs/textes.txt` : tous les textes du jeu
- `outils/` : générateurs (modèles, sons, interface, portraits)
- `source/` : le jeu et son éclairage
- `conception/` : décisions, règles de l'histoire et fiches de personnages

Test automatique : `make SUF=_test DEF=-DAUTOTEST=4`, un robot joue la démo du début à la fin
(journal dans `sdmc:/angel_test.txt`).

Polices : Jersey 15 et Cinzel, licence SIL OFL (`gfx/licences/`).
