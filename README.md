# Royaume des Yōkai

Shoot ’em up 2D en C++17 et SDL3, réalisé par Andy dans le cadre du projet Gaming Campus.

Une prêtresse traverse le Sanctuaire des esprits puis le Royaume des ténèbres. Le premier niveau défile verticalement, le second horizontalement. Pour gagner, il faut terminer les vagues et vaincre Yamata no Orochi.

## Lancer le jeu sous Windows

1. Récupérer la branche `Dev` et extraire l’archive complète si nécessaire.
2. Ouvrir `Projet Shoot 'em up.slnx` dans Visual Studio avec les outils de développement C++ pour bureau et le jeu d’outils MSVC v145.
3. Choisir **Release | x64**, puis lancer avec **Ctrl + F5**. Pour déboguer, choisir **Debug | x64** et appuyer sur **F5**.

Le dépôt contient les en-têtes et les bibliothèques SDL3 x64. Le script `Installer_SDL3.bat` télécharge les fichiers binaires si ceux-ci manquent. Il nécessite Internet.

Le jeu s’ouvre en plein écran avec une résolution logique de 800 × 600. En cas d’erreur de chargement, vérifier que le répertoire de travail de Visual Studio est `$(ProjectDir)`, à côté des dossiers `assets` et `levels`.

### Lancer la version compilée sur un autre PC

La compilation x64 copie la DLL de SDL3. Pour lancer le jeu hors de Visual Studio, copier aussi les deux dossiers complets à côté de l’exécutable et démarrer depuis ce dossier.

```text
Projet Shoot 'em up.exe
SDL3.dll
assets/
    audio/
    backgrounds/
    sprites/actors/
    vfx/
levels/
    level1.txt
    level2.txt
```

## Commandes AZERTY

| Touche | Action |
|---|---|
| Z, Q, S, D | Se déplacer |
| Souris et clic gauche maintenu | Tirer vers le pointeur |
| Espace | Tirer vers le haut au niveau 1, vers la droite au niveau 2 |
| Échap | Mettre en pause, reprendre ou quitter un écran d’information |
| Z / S et Entrée | Naviguer dans les menus et valider |
| Q / D et Entrée | Choisir et valider une amélioration |
| F3 | Afficher ou masquer le panneau de diagnostic en jeu |

## Combat et progression

La prêtresse commence avec trois points de vie. Les ennemis vaincus rapportent du score et de l’expérience. À chaque montée de rang, trois améliorations sont proposées. Le choix peut renforcer les dégâts, la cadence, la vitesse, la vie maximale ou le tir multiple. Après validation, la prêtresse bénéficie de deux secondes d’invulnérabilité.

| Rareté | Probabilité de base par tirage |
|---|---:|
| Commun | 50 % |
| Peu commun | 25 % |
| Rare | 15 % |
| Épique | 8 % |
| Légendaire | 2 % |

Le tir multiple est disponible à partir de la rareté Rare. Les PV maximum et le nombre de tirs simultanés sont plafonnés à cinq.

Les Kitsune tirent en éventail. Les Tengu lancent des shurikens à trajectoire sinusoïdale. Les Oni s’arrêtent sur le terrain et tirent par rafales ciblées.

### Yamata no Orochi

| Vie restante | Attaques |
|---|---|
| Plus de 50 % | Cercles de projectiles et tirs ciblés |
| De 50 % à plus de 25 % | Attaque spéciale à l’entrée en phase, puis spirales, cercles et tirs ciblés |
| 25 % ou moins | Spirales accélérées et rafales de trois tirs combinées aux cercles toutes les 3,2 secondes |

## Modifier les niveaux

Les fichiers `levels/level1.txt` et `levels/level2.txt` décrivent les vagues. Exemple minimal de structure pour un niveau classique :

```text
TITLE Sanctuaire des esprits
SPEED 120
LENGTH 7200
END CLEAR
SPAWN Kitsune 240 3
SPAWN Tengu 1440 2
SPAWN Oni 2640 3
```

- `SPEED` indique la vitesse de progression en unités par seconde. `LENGTH` fixe la distance totale.
- `SPAWN` précise le type, la distance de déclenchement et la voie de 0 à 7. À la vitesse 120, une distance de 240 déclenche l’apparition après deux secondes de jeu actif.
- Les voies vont de gauche à droite au niveau 1 et de haut en bas au niveau 2. La direction est définie dans le code.
- `END CLEAR` demande de terminer les vagues et de vider le terrain. `END BOSS` exige aussi la défaite du boss. Le second niveau contient `SPAWN Orochi 12600 3`.
- Les lignes commençant par `#` sont des commentaires.

## Organisation du code

| Fichiers | Rôle |
|---|---|
| `main.cpp`, `runApplication.cpp` | Démarrage, événements, temps entre deux images et arrêt de SDL |
| `jeu.cpp`, `jeu.h` | État du jeu, déplacements, tirs, collisions et transitions |
| `enemy.cpp`, `boss.cpp` | Statistiques des ennemis et attaques d’Orochi |
| `level.cpp`, `Upgrade.cpp` | Lecture des niveaux et améliorations |
| `menu.cpp`, `affichage.cpp` | Navigation, décors, personnages et interface |
| `assets.cpp`, `animation.cpp`, `vfx.cpp`, `audio.cpp` | Ressources, animations, effets visuels et son |

## Vérifications avant présentation

- Ouvrir Commandes et Crédits, revenir avec Échap puis lancer une partie.
- Tester les deux modes de tir, la pause, les améliorations et le retour au menu.
- Vérifier le changement de direction, le fondu musical avant le boss, les phases et l’écran de victoire.
- Perdre une partie puis rejouer pour vérifier la réinitialisation.
- Utiliser F3 pendant une vague dense pour relever les FPS, les temps de mise à jour et de rendu ainsi que le nombre de projectiles.
- Tester la copie Release depuis un dossier séparé avec les ressources et les deux niveaux.

## Crédits

| Contribution | Auteur ou source |
|---|---|
| Conception, intégration et programmation | Andy, Gaming Campus |
| Bibliothèque multimédia | [SDL3](https://github.com/libsdl-org/SDL) |
| Prêtresse | [Tidy Forge — Shrine Maiden Companion](https://tidyforge.itch.io/desktop-pet-shrine-maiden-companion-free-sample) |
| Kitsune | [Rudy Azuma — Kitsune Character Sprite](https://rudy-azuma.itch.io/kitsune-character-sprite) |
| Oni | [Kelano Studio — Demon](https://kelano-studio.itch.io/demon-6rx64) |
| Tengu, Orochi, décors et bruitages de dégâts, de rang et d’invocation | [Otomusu — Japanese Fantasy RPG](https://otomusu.com/en/game-kits/wafu-rpg/) |
| Effets visuels | [PVFX Foundry — nerijs](https://nerijs.itch.io/pvfx-foundry), [PVFX Studio](https://pvfx.deimos.studio/) |
| Sons de tir et d’impact | Synthèse dans `audio.cpp` |
| Musiques du menu, des niveaux et d’Orochi | Boucles synthétisées pour le projet |

Les ressources tierces restent soumises aux conditions de leurs créateurs. Consulter les pages sources avant toute réutilisation séparée.
