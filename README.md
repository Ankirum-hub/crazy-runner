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
- **Police** : un premier frottement l'attire ; un second dans les 7 secondes et tu es arrêté. Un choc de
  face termine la partie.

## Installer sur 3DS

![QR code](docs/qr-3ds.png)

Dans FBI : « Remote Install », puis « Scan QR Code ». FBI range le jeu dans `/3ds/CrazyRunner/` ; le lancer
ensuite depuis le Homebrew Launcher. Le QR code reste le même d'une version à l'autre : il pointe vers
`3ds/CrazyRunner.3dsx` sur la branche `main`.

Sans QR code : copier ce fichier dans le dossier `/3ds/` de la carte SD.

## Compiler

```powershell
.\build.ps1 test     # règles du jeu + 300 parties jouées par le robot
.\build.ps1 win      # build\CrazyRunner.exe
.\build.ps1 3ds      # build\CrazyRunner.3dsx
.\build.ps1 release  # refait 3ds\CrazyRunner.3dsx, le fichier que le QR code télécharge
.\build.ps1 models   # refait les modèles avec Blender
```

Outils : [w64devkit](https://github.com/skeeto/w64devkit) (variable `W64DEVKIT`),
[devkitPro](https://devkitpro.org) avec les paquets 3DS, [Blender](https://www.blender.org) 5 (variable `BLENDER`).

## Organisation

- `src/core` : tout le jeu, sans code propre à une machine. `game.c` contient les règles, `road.c` la route,
  `view.c` fabrique la liste de ce qu'il faut dessiner, `bot.c` conduit pendant la démo et les tests.
- `src/platform/win32`, `src/platform/n3ds` : fenêtre, commandes, affichage de la liste, sauvegarde.
- `src/gen` : modèles exportés par `tools/build_models.py`. Ne pas modifier à la main.
- `tests` : `test_core.c`, `shots.ps1` (captures Windows), `emu3ds.ps1` (essai dans Azahar).

Un portage consiste à écrire un nouveau dossier dans `src/platform`. Les ombres et les contours sont déjà
dans les modèles : la machine n'a besoin ni de lumières ni de textures.
