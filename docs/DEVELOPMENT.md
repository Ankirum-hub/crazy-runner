# Crazy Runner : notes de développement

Page de présentation du jeu : [README](../README.md).

Images de cette page : `docs/page/`, légères (WebP, deux fois la taille affichée). Après un changement de carte : `python3 tools/paint_page.py`.

Course sans fin sur une autoroute japonaise des années 90, en cel-shading, pour New 3DS et Windows
(portage PSP envisagé). Vingt-deux voitures à collectionner, une route générée à l'infini, un trafic
de vingt véhicules, des pièces et la police.

![Tokyo de nuit](preview/night.png)

![ANKI Horizon 31](preview/horizon_rear.png)

## Jouer

| Action | Windows | Manette Xbox | 3DS |
| --- | --- | --- | --- |
| Tourner | Flèches, Q/D ou A/D | Stick ou croix | Stick ou croix |
| Sauter | Espace, Haut, Z ou W | A | A ou Haut |
| S'aplatir | Bas, S ou Ctrl | B ou Bas | B ou Bas |
| Démarrer | Entrée | Start ou A | START ou écran tactile |
| Pause | Échap, P ou Entrée | Start | START |
| Changer de radio | 1 et 2 | LB et RB | L et R |
| Écran titre : voiture, couleur, livrée | Gauche/Droite, Haut/Bas, L | les mêmes, Y | les mêmes, ou écran tactile |
| Menu de pause : ligne, valider | Haut/Bas, Entrée | Haut/Bas, A | Haut/Bas, A ou écran tactile |
| Options (écran titre), retour au menu (fin de partie) | O, puis Échap | B | B ou écran tactile |
| Garage (écran titre et fin de partie), page suivante | Tab ou G | X | X ou écran tactile |
| Garage : comparer la voiture montrée à la sienne | C | Select | SELECT ou écran tactile |

Windows : le jeu s'ouvre en plein écran, F11 ou Alt+Entrée pour une fenêtre (le choix est gardé), F3 pour les images par seconde.
Les manettes Xbox, Switch Pro, PS4 et PS5 marchent sans réglage, et l'écran montre leurs boutons ; A confirme et B annule là où ils
sont écrits. Partie, garage et réglages sont dans `%APPDATA%\CrazyRunner`, « MY MUSIC » lit le dossier `Musique\Crazy Runner`. 3DS : SELECT, hors du garage, affiche les images par seconde et la charge ; L+R sur
l'écran titre pour quitter.

Sous Windows, la souris marche dans tous les menus : ce qui peut être cliqué est noté pendant le dessin (`zone` dans `view_pc.h`).
Les options ont trois lignes de plus : CONTROLS montre toutes les touches et permet de les changer (trois par action, deux jeux tout
prêts), VIBRATION coupe celle des manettes Xbox, MY MUSIC ouvre le dossier des morceaux. Règles des touches : `src/platform/win32/keys.c`,
gardées dans `controls.txt`, testées par `tests/test_keys.c`.

- **Quatre voies** : il reste toujours un passage, et souvent deux ou trois, dont un qui rapporte plus (`tests/test_ways.c` le vérifie à toutes les vitesses).
- **Vitesse** : elle monte sans fin, d'environ 10 km/h par minute après les premières minutes (`game_speed`). Au-delà de 370 km/h les rangées s'espacent, pour garder le temps de lire la route.
- **Score** : un mètre, une pièce ou un saut valent d'autant plus que la voiture va vite. Le multiplicateur est à côté du score : X1 à 100 km/h, X2 à 200, X3 à 300, puis la qualité « Score » de la voiture. La barre de vitesse est pleine à 300 km/h, le chiffre continue.
- **Camion** : à éviter, ou à prendre par le toit.
- **Voiture** : saute par-dessus. Retomber sur son toit fait rebondir (50 points fois le multiplicateur, affichés à côté de la voiture). L'ARROW violette ou rose des bosozoku zigzague entre deux voies.
- **Camion à rampe** : roule dessus pour décoller et passer de toit en toit. Les pièces y valent double.
- **Dépanneuse TANAKA RESCUE** : un petit tremplin, juste assez haut pour atteindre le toit du camion suivant.
- **Pick-up et 4x4 TOTOCAT** : aplatis-toi pour passer dessous. Au premier véhicule haut de la partie, des flèches au sol, un cadre lumineux et la touche à l'écran montrent le passage.
- **TANAKA AGRI** : l'engin agricole haut sur roues ; on passe dessous de la même façon.
- **Taxi vert TOTOCAT** : il change de voie sans prévenir. Il se saute comme une berline.
- **Citerne ANKI** : son toit rond glisse et te pousse sur le côté. **Car NATSUMI TOUR** : le plus long toit.
- **NATSUMI CARGO** : le camion de déménagement perd ses cartons. En toucher un ralentit et attire la police, sans finir la partie.
- **NATSUMI 林業** : le camion de bois perd ses troncs, qui barrent toute la route. Saute ou aplatis-toi ; en toucher un ralentit et attire la police.
- **Camionnette de patates douces** : on l'entend avant de la voir ; elle sème des pièces, mais elle est trop haute pour être sautée.
- **Travaux** : ils ne bougent pas et barrent les quatre voies. Les flèches au sol montrent le passage : blanches, la voie est libre ;
  orange, saute la tranchée ; vertes, aplatis-toi sous le tube de béton (1,1 m). Les panneaux lumineux et les lampes rouges ferment les autres voies.
- **Convoi** : après une rampe, les toits de camions se suivent en quinconce. Change de toit par le côté ou
  saute les trous ; les deux autres voies restent ouvertes au sol.
- **Radio** : six stations (city pop, eurobeat, jungle, jazz, classique, J-pop) et leurs animateurs japonais, une station « MY MUSIC » pour tes propres morceaux, et la position « off ». La station choisie est gardée.
- **Moteurs** : dix familles (six en ligne, quatre cylindres, kei, rotatif, flat-six, V6, V8, V12, huit en ligne ancien, limousine), chacune avec son ordre d'allumage et son échappement, calculés sans enregistrement (`src/core/engine.c`, une ligne par voiture dans `CAR_ENGINE`).
- **Hinata** : elle nomme les lieux à la sortie des tunnels et suit le meilleur score, sans jamais couper un animateur (`talk_step` dans `src/core/voice.c`, `tests/test_talk.c`).
- **Sortie d'autoroute (出口)** : un panneau vert l'annonce. Serre à gauche quand la voie de sortie s'ouvre et la voiture part quelques
  secondes sur une petite route sans trafic, pleine de pièces, avant de revenir sur l'autoroute. Reste sur la route pour ne pas la prendre.
- **Aire de repos (P)** : toutes les 4 à 5 minutes (la première vers 2 minutes), le panneau est bleu et la sortie traverse un grand parking, à la même vitesse.
  Deux portiques s'y dressent côte à côte : passe dans celui du bonus que tu veux. Café, les aimants durent 20 s jusqu'à l'aire suivante ; ramen, pièces + 50 %
  pendant une minute ; plein d'essence, un turbo au retour sur l'autoroute ; maneki-neko, score + 50 % pendant une minute (`src/core/exits.h`, `tests/test_rest.c`).
- **Bonus** : l'aimant au bout d'un bras articulé sur le toit attire les
  pièces 10 s, le turbo va 1,4 fois plus vite, triple le score et double les pièces 6 s, avec une vie supplémentaire tant qu'il dure.
  Essai de la version DEV (`CR_PASS_KEY`, `src/core/pass.h`, `tests/test_pass.c`) : pendant le duel, Y donne 2,5 s de vitesse pour dépasser le
  rival, sans bonus ni vie, seulement à moins de 14 m derrière lui, puis 25 s d'attente. `CR_NO_PASS` l'enlève.
- **Clé à molette** : après un accident, elle répare la voiture et la course continue (Y ou l'écran tactile, R sous Windows). Les clés s'accumulent.
  On en gagne une avec les six lettres R E P A I R trouvées sur la route (une fois par jour, à la date de la console ; les lettres restent d'une course à l'autre),
  et une tous les 300 000 points cumulés. Au garage : 3 000 pièces. Juste après un accident : 3 000, puis 6 000, 12 000… dans la même course (`garage_crash_price`).
- **Défi du jour** : le même pour tout le monde à une date donnée (`src/core/daily.c`). 300 pièces le lundi, le mardi et le jeudi, 800 le
  mercredi et le vendredi, une clé le samedi et le dimanche ; une seule récompense par jour, versée à la fin de la course. Le bandeau de l'écran
  titre ouvre sa page (écran tactile ; sous Windows la souris ou C, touche réglable `PK_MORE`).
- **Missions et rang** (`src/core/career.c`) : trois missions en cours, payées 100, 200 ou 400 pièces dès qu'elles sont finies et aussitôt remplacées.
  Leurs étoiles font monter le rang du pilote, dix rangs de ROOKIE à LEGEND OF THE PASS. La fin de course montre l'objectif le plus proche.
- **Péage (料金所)** : quatre files, annoncées en haut de l'écran. La file violette (EXPRESS) donne un turbo, la verte est ouverte et pleine de
  pièces, les rouges sont fermées par une barrière : la casser ralentit et attire la police. Elle se saute, ou se passe en s'aplatissant.
- **Trafic** : clignotant avant de changer de voie, feux stop en freinant, et des klaxons différents selon le véhicule quand tu lui coupes la route. Seuls les taxis verts tournent sans clignotant.
- **Police** : un premier frottement l'attire ; un second avant la fin de la poursuite (7 secondes, puis 11 et 14) et tu es arrêté. Un choc de
  face termine la partie. Dès la deuxième poursuite, une voiture vient à ta hauteur et te pousse d'une voie : écarte-toi ou saute (100 points).
  Ensuite la police barre la route : passe par la voie ouverte (300 points et poursuite finie). Les patrouilles semées s'additionnent dans la sauvegarde (`garage_shaken`).
- **Accidents** : chaque véhicule a le sien (`src/core/crash.h`).

## Menus

Sur 3DS, l'illustration de Hinata au bord de la route s'affiche pendant le chargement, la caméra s'approche, puis le titre arrive ; un bouton passe l'animation. Après 15 secondes sans
toucher à rien, la voiture roule toute seule ; un bouton ramène au titre. Images : `art/intro`, puis `python3 tools/paint_intro.py`.

La pause permet de reprendre (3, 2, 1, puis la route repart), recommencer, régler les options ou quitter vers l'écran titre ; quitter demande une confirmation, et le
score et les pièces de la course comptent quand même. Les options règlent le volume de la radio, des bruitages et de la voix de Hinata,
et mènent aux crédits. Règles dans `src/core/menu.c`, dessin dans `build_menu` (`src/core/view.c`), volumes gardés dans `garage.txt`.

## Garage

Dès le lancement, l'écran du bas montre la voiture choisie et Hinata dans leur atelier (`view_build_low`) : on y change de voiture
parmi celles déjà achetées, de couleur et de livrée. Avec une seule voiture, les flèches ouvrent le garage sur les suivantes.
Dans le garage, X passe des voitures à la garde-robe puis aux outils, où les clefs à molette se vendent (`WRENCH_PRICE`), et aux capsules.
COMPARE met la voiture montrée à côté de la sienne, qualité par qualité (100 % = HORIZON 31) ; la meilleure valeur est encadrée. Dessin : `build_compare_bottom` et `pc_compare`.

![Garage](preview/garage.png)
![Écran titre](preview/title.png)

Les pièces de chaque partie s'ajoutent aux économies, qui servent à acheter les voitures. Gauche et Droite changent de voiture,
Haut et Bas sa couleur, A achète (avec confirmation) ou choisit, START démarre avec elle, B revient. Tout marche aussi au stylet.

| Voiture | Virage | Score | Pièces | Prix |
| --- | --- | --- | --- | --- |
| ANKI Horizon 31 | 3 | 3 | 3 | offerte |
| TANAKA Minimo | 2 | 3 | 4 | 500 |
| RENÉ 12 Turbo | 2 | 4 | 3 | 800 |
| PAULO 520 GTX | 4 | 3 | 2 | 1 000 |
| TANAKA Bite | 5 | 2 | 2 | 1 500 |
| NATSUMI Matata | 5 | 3 | 2 | 2 000 |
| ANKI Horizon 32 | 4 | 3 | 3 | 3 000 |
| NATSUMI Dorito | 4 | 4 | 2 | 4 000 |
| ANKI Prettylady 30 | 3 | 3 | 4 | 5 000 |
| BORSCHT 119 | 5 | 2 | 4 | 6 000 |
| NATSUMI Space | 3 | 4 | 3 | 6 500 |
| ANKI Horizon 34 | 4 | 4 | 3 | 8 000 |
| TANAKA XNS | 5 | 3 | 3 | 9 500 |
| TOTOCAT 1000 GTO | 3 | 3 | 5 | 12 000 |
| BORSCHT Dark Raven | 5 | 4 | 2 | 14 500 |
| ROLI-POLI Gold Soul | 2 | 4 | 5 | 16 000 |
| FIORINNA Pestorosso | 4 | 4 | 4 | 20 000 |
| TORINO Coach | 3 | 5 | 4 | 24 000 |
| BURITTO 112 | 5 | 4 | 3 | 32 000 |
| FIORINNA GT45 | 5 | 5 | 2 | 40 000 |
| BURITTO 53 | 2 | 5 | 5 | 60 000 |
| ANKI Horizon 33 500L | 5 | 5 | 5 | 80 000 |
| TOTOCAT 86 | 5 | 4 | 3 | défi : battre le rival du mont Haruna |
| TANAKA Capybara Van | 3 | 4 | 5 | défi : les 24 timbres |
| TOTOCAT Arrow Patrol | 4 | 5 | 3 | défi : semer 50 patrouilles |

Les voitures de défi ne se vendent pas : le garage n'en montre qu'une ombre et l'exploit à faire (`garage_feat`, `src/core/garage.c`).

La page CAPSULES suit les outils : une machine à capsules, une surprise par capsule et jamais deux fois la même. Les capsules se gagnent
avec les pièces ramassées sur la route (500, puis 250 de plus à chaque fois, 3 250 au plus) et ne se vendent pas. Règles : `src/core/capsules.h`.

3 est la conduite de l'Horizon 31. Le robot gagne environ 200 pièces en 1 minute et 520 en 2 minutes (`tests/earnings.c`).
« Score » multiplie tous les points de la course et « Pièces » la valeur des pièces, avec la même échelle : x0,6, x0,8, x1, x1,25 et x1,5.
L'une ne change rien à l'autre, et toutes les voitures sautent aussi haut. Le garage les montre par prix croissant (`car_place`). Ajouter une voiture : un nom dans `CarId`, une ligne dans `src/core/cars.c` et une ligne
dans `CAR_LOOK` (`src/core/view.c`). Sauvegarde : `garage.txt`, à côté de `best.txt`.

![Garde-robe](preview/wardrobe.png)

X passe des voitures à la garde-robe de Hinata et retour. A achète (avec confirmation) ou lui fait porter la tenue ; essayer est gratuit.
Tenues : uniforme (offert), office lady 500, street racer 1 000, maid 2 000, hakama 3 500, idol 6 000, designer 10 000, princess 20 000.
Ajouter une tenue : un nom dans `OutfitId`, une ligne dans `src/core/outfits.c`, et son modèle dans `src/core/view.c`.

## Installer sur 3DS

| Avec icône sur le menu HOME (`.cia`) | Pour le Homebrew Launcher (`.3dsx`) |
| --- | --- |
| ![QR code cia](qr-cia.png) | ![QR code 3dsx](qr-3ds.png) |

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
.\build.ps1 liveries # refait les livrées itasha (Chrome ou Edge doit être installé)
.\build.ps1 ui       # refait les lettres et les icônes de l'interface (Chrome ou Edge, et la police Inter de Blender)
.\build.ps1 radio    # refait les stations de radio à partir de music\ et de tools\radio
```

Outils : [w64devkit](https://github.com/skeeto/w64devkit) (variable `W64DEVKIT`),
[devkitPro](https://devkitpro.org) avec les paquets 3DS, [Blender](https://www.blender.org) 5 (variable `BLENDER`).
Pour le `.cia` : [makerom](https://github.com/3DSGuy/Project_CTR) (variable `MAKEROM`) et
[bannertool](https://github.com/carstene1ns/3ds-bannertool) (variable `BANNERTOOL`).

**Version DEV** (pour les essais, sur Mac ou Linux) : `./build.sh 3ds && ./build.sh dev` donne aussi `build/CrazyRunnerDev.cia` et `.3dsx`.
C'est le même code avec `CR_DEV`, que la console prend pour un autre jeu : numéro 0xFADE1, nom « Crazy Runner DEV », dossier
`/3ds/CrazyRunnerDev`. Elle commence avec 10 000 000 de pièces, 1 000 clefs et 10 capsules ; tout ce qui se gagne en jouant est là (voitures de
défi, timbres, tuning, carte secrète, capybara), les autres voitures et les tenues restent à acheter. Garder Y appuyé au lancement efface sa
sauvegarde. MY MUSIC lit les morceaux de `/3ds/CrazyRunner/music`. Le « DEV » rouge du logo, de l'icône et de la bannière vient de
`tools/dev_art.py`, à relancer si l'une de ces images change. Règles : `start_dev` dans `src/core/garage.c`.
Essai en cours : la version DEV a **trois voies** au lieu de quatre (`CR_LANES=3`, posé par `build.sh dev` ; `CR_LANES=4 ./build.sh dev` rend les quatre).
Les modèles qui passent au-dessus de la route sont resserrés au chargement (`src/core/narrow.h`). Essais sous Linux : `CR_FLAGS=-DCR_LANES=3 tests/test_core.sh`,
images : `CR_FLAGS="-DCR_DEV -DCR_LANES=3" tests/shots.sh ...`. Le jeu normal n'est jamais compilé avec cette option.

L'icône, le logo et l'aperçu 3D du menu HOME viennent des images de `art/` : `tools/art.py` (pillow), puis
`tools/banner3d.py` (Blender) et `tools/banner_cgfx.py` ([pycgfx](https://github.com/skyfloogle/pycgfx)) ; copier le résultat dans
`src/platform/n3ds/cia/banner.cgfx`. Pour revenir à une bannière plate : `makebanner -i banner.png` dans `build.ps1`.

Le son joué sur l'icône du menu HOME, `src/platform/n3ds/cia/banner.wav`, vient de `tools/banner_sound.py` (`start`, `voice` ou `jingle`) :
toujours en stéréo et 3 secondes au plus, sinon la console fait entendre des parasites.

## Radio et sons

Pour ajouter un morceau : copier le fichier (wav, flac, ogg ou mp3) dans un dossier `music` à la racine, ajouter une
ligne sous sa station dans `tools/radio/stations.txt`, puis lancer `.\build.ps1 radio`. Les phrases des animateurs
sont dans `tools/radio/hosts.txt` ; les refaire demande [VOICEVOX CORE](https://github.com/VOICEVOX/voicevox_core)
(variable `VOICEVOX`). Les bruitages sont calculés par le jeu, sans fichier. Sources et licences : [CREDITS.md](../CREDITS.md).

**La voix de Hinata** : ses répliques sont dans `tools/voice/lines.txt`, avec leur sens en anglais pour les tests (rien n'est affiché à l'écran). Pour une nouvelle
voiture, ajouter une ligne `car_<clé de cars.c>`, puis lancer `.\build.ps1 voice` (il ne refait que les phrases modifiées
et ne touche pas à la radio). `src/core/voice.c` décide quand elle parle ; ailleurs, `voice_say("outfit_maid")` suffit.
Une réplique absente est simplement passée sous silence. `build.ps1 test` signale les voitures sans voix.

**Ta propre musique sur la console** : copier des fichiers mp3, ogg ou flac dans `/3ds/CrazyRunner/music` sur la carte SD
(les sous-dossiers marchent aussi), puis relancer le jeu. La station « MY MUSIC » les joue dans le désordre et règle leur
volume. Ces fichiers restent sur la carte : ils ne vont ni dans le dépôt ni dans le jeu publié. Les m4a ne sont pas lus.

Sur la console, le son demande le fichier `/3ds/dspfirm.cdc`. S'il manque, le jeu affiche « NO SOUND » : ouvrir le menu
Rosalina (L + bas + SELECT), puis « Miscellaneous options », puis « Dump DSP firmware ».

## Organisation

- `src/core` : tout le jeu, sans code propre à une machine. `game.c` contient les règles, `road.c` la route,
  `view.c` fabrique la liste de ce qu'il faut dessiner, `bot.c` conduit pendant la démo et les tests.
- `src/platform/win32`, `src/platform/n3ds` : fenêtre, commandes, affichage de la liste, sauvegarde.
- `src/core/audio.c` : radio, moteur, sirène et bruitages, sans code propre à une machine. `src/platform/n3ds/sound.c`
  le branche sur la 3DS, `src/platform/win32/sound.c` sur Windows, où les morceaux et la voix sont dans le programme.
- Windows seulement (`CR_PC`) : `src/core/view_pc.h` place tout sur un seul écran, `src/core/view_pc_keys.h` dessine les touches et les
  boutons, `src/platform/win32/pad.c` lit les manettes, et `src/hd` contient les mêmes textures trois fois plus fines (`build.ps1 hd`,
  à relancer quand une texture de `src/gen` change).
- `src/gen` : modèles et textures exportés par `tools/build_models.py`. Ne pas modifier à la main.
- `tools/traffic_models.py`, `tools/paint_traffic.py` : les véhicules du trafic. Leurs dimensions et leur comportement sont dans
  `obstacle_shape` et `spawn_special` (`src/core/game.c`), leur aspect dans `LOOK` (`src/core/view.c`).
- `tests` : `test_core.c`, `test_street.sh` (péages, police, klaxons, accidents), `test_room.c` (chaque image tient dans la place prévue par `view.h`, sorties comprises), `shots.ps1` (captures Windows), `models.ps1` (un modèle seul), `gpu_cost.c` (travail demandé
  à la puce graphique de la 3DS, que l'émulateur ne montre pas), `emu3ds.ps1` (essai dans Azahar).

Un portage consiste à écrire un nouveau dossier dans `src/platform`. Les textures sont
peintes par `tools/paint.py` (1024x1024 au plus), l'ombrage est une petite image lue avec la normale du sommet et les
contours sont une coque retournée dont le shader règle l'épaisseur.
