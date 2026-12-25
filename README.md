# Crazy Runner

Course sans fin sur une autoroute japonaise des années 90, en cel-shading, pour New 3DS et Windows
(portage PSP envisagé). Prototype : une voiture (ANKI Horizon 31), une route générée à l'infini, quatre
types d'obstacles, des pièces et la police.

![ANKI Horizon 31](docs/preview/horizon_rear.png)

## Jouer

| Action | Windows | Manette Xbox | 3DS |
| --- | --- | --- | --- |
| Tourner | Flèches, Q/D ou A/D | Stick ou croix | Stick ou croix |
| Sauter | Espace ou Haut | A | A ou Haut |
| S'aplatir | Bas, S ou Ctrl | B ou Bas | B ou Bas |
| Démarrer, pause | Entrée | Start | START ou écran tactile |

Windows : F11 pour le plein écran. 3DS : SELECT affiche les images par seconde et la charge ; L+R sur
l'écran titre pour quitter.

- **Camion** : à éviter, ou à prendre par le toit.
- **Voiture** : saute par-dessus. Retomber sur son toit fait rebondir (+50).
- **Camion à rampe** : roule dessus pour décoller et passer de toit en toit. Les pièces y valent double.
- **Pick-up** : aplatis-toi pour passer dessous.
- **Convoi** : après une rampe, les toits de camions se suivent en quinconce. Change de toit par le côté ou
  saute les trous ; la troisième voie reste toujours libre au sol.
- **Bonus** : le jet fait voler la voiture 7 s, l'aimant sur le capot attire les pièces 10 s, le turbo double la
  vitesse et triple le score 6 s, avec une vie supplémentaire qui sert au prochain choc de face.
- **Police** : un premier frottement l'attire ; un second dans les 7 secondes et tu es arrêté. Un choc de
  face termine la partie.

## Installer sur 3DS

| Avec icône sur le menu HOME (`.cia`) | Pour le Homebrew Launcher (`.3dsx`) |
| --- | --- |
| ![QR code cia](docs/qr-cia.png) | ![QR code 3dsx](docs/qr-3ds.png) |

Dans FBI : « Remote Install », puis « Scan QR Code ». Les QR codes restent les mêmes d'une version à l'autre :
ils pointent vers `3ds/CrazyRunner.cia` et `3ds/CrazyRunner.3dsx` sur la branche `main`. Les deux versions sont
identiques et partagent le même meilleur score.

Sans QR code : copier `CrazyRunner.3dsx` dans le dossier `/3ds/` de la carte SD, ou installer le `.cia` avec FBI.

## Compiler

```powershell
.\build.ps1 test     # règles du jeu + 300 parties jouées par le robot
.\build.ps1 win      # build\CrazyRunner.exe
.\build.ps1 3ds      # build\CrazyRunner.3dsx et .cia
.\build.ps1 release  # refait les fichiers de 3ds\ que les QR codes téléchargent
.\build.ps1 models   # refait les modèles avec Blender
```

Outils : [w64devkit](https://github.com/skeeto/w64devkit) (variable `W64DEVKIT`),
[devkitPro](https://devkitpro.org) avec les paquets 3DS, [Blender](https://www.blender.org) 5 (variable `BLENDER`).
Pour le `.cia` : [makerom](https://github.com/3DSGuy/Project_CTR) (variable `MAKEROM`) et
[bannertool](https://github.com/carstene1ns/3ds-bannertool) (variable `BANNERTOOL`).

## Organisation

- `src/core` : tout le jeu, sans code propre à une machine. `game.c` contient les règles, `road.c` la route,
  `view.c` fabrique la liste de ce qu'il faut dessiner, `bot.c` conduit pendant la démo et les tests.
- `src/platform/win32`, `src/platform/n3ds` : fenêtre, commandes, affichage de la liste, sauvegarde.
- `src/gen` : modèles exportés par `tools/build_models.py`. Ne pas modifier à la main.
- `tests` : `test_core.c`, `shots.ps1` (captures Windows), `emu3ds.ps1` (essai dans Azahar).

Un portage consiste à écrire un nouveau dossier dans `src/platform`. Les ombres et les contours sont déjà
dans les modèles : la machine n'a besoin ni de lumières ni de textures.
