# Angel and the Freezing Memory

Jeu **Nintendo 3DS** (homebrew) en vraie 3D : aventure, combats et énigmes dans les années 1980, en pleine
Guerre froide, aux portes de Stalingrad. Histoire et personnages imaginés par **DidiKaria** (NounoursCorp),
dans le même univers que [Angel and The Life Broken](https://github.com/AngelGitHub17/AngelAndTheLifeBroken).

> Projet en cours de développement — **démo 0.17**, textes provisoires.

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
| Y | Angel : pistolet. Elior : téléportation. Ghost : tir rapide ; maintenir pour viser à la lunette, relâcher pour tirer |
| X | Angel et Elior (maintenir) : cristal pour se soigner, bouclier. Ghost : boire une fiole |
| Croix gauche / droite | Changer de personnage |
| Croix haut | Changer la tenue d'Elior ; avec Ghost, choisir la fiole |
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

GitHub s'en charge (`.github/workflows/publier.yml`) :

1. Changer `VERSION` dans le `Makefile` (par exemple `0.13`).
2. Ajouter la partie `## 0.13` dans `NOUVEAUTES.md` : c'est le texte de la release.
3. Envoyer sur `main`. La release `v0.13` se crée avec ses fichiers, et NounoursStore la trouve toute seule.

- Sans changement de `VERSION`, GitHub vérifie seulement que le jeu se compile.
- Les joueurs reçoivent toujours le jeu complet : `maj_natives` est à `false` dans `paquet.json`, car sur la vraie 3DS une petite mise à jour s'installe mais l'ancien jeu se lance encore.
- Avec `maj_natives` à `true`, ils reçoivent une petite mise à jour (`-maj.cia`). Si elle dépasse la moitié du jeu, le jeu complet est publié à la place.
  Pour le demander exprès : `COMPLET:=0.17` dans le `Makefile` (le même numéro que `VERSION`).
- Un envoi a échoué ? *Actions > Publier le jeu > Run workflow* le relance.
- Ne jamais supprimer le `base-X.Y.json` joint à une release : il sert à calculer les mises à jour suivantes.
- Ne jamais changer `UniqueId` dans `cia/jeu.rsf`.
- Dans le code, ouvrir les données avec `majOuvrir` ou `majChemin` (`source/maj.h`), jamais avec `romfs:/`.

### Le dépôt

- `romfs/textes.txt` : tous les textes du jeu
- `outils/` : générateurs (modèles, sons, interface, portraits)
- `source/` : le jeu et son éclairage
- `conception/` : décisions, règles de l'histoire et fiches de personnages

Test automatique : `make SUF=_test DEF=-DAUTOTEST=4`, un robot joue la démo du début à la fin
(journal dans `sdmc:/angel_test.txt`).

Polices : Jersey 15 et Cinzel, licence SIL OFL (`gfx/licences/`).
