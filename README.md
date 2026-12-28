# Virtualcockpit++ : code source / source code

Digital cockpit and HUD mod for GTA VI, by **Jeffaz** (`jeffazmods`). Version **1.0.0**.
**All rights reserved**: this code can be read and checked, not copied, modified or redistributed. See [LICENSE](LICENSE).

Compteur numérique et HUD pour GTA VI, par **Jeffaz**. **Tous droits réservés** : ce code peut être lu et vérifié, pas copié, modifié ni redistribué.

## Published files / Fichiers publiés

| File in the mod | Source |
|---|---|
| `Virtualcockpit++.asi` | `virtual-cockpit/module.cpp` and its `.h` files |
| `virtual_cockpit.luau` | `virtual-cockpit/publier.luau` |
| `virtualcockpit_carte.bin` | made by `virtual-cockpit/faire_carte.py` and `poser_icones.py` |

Build the module on Windows with Visual Studio Build Tools 2022: `virtual-cockpit/compiler-module.cmd`.

## What it does / Ce qu'il fait

- The `.asi` draws the cockpit and reads data from the game's memory. It writes there to mute the door-open chime, then restores it, and to hide or replace the game's own displays while the cockpit is shown.
- The Luau script reads the car, handles the buttons, the driving modes and the settings.
- Nothing is sent over the Internet.

Le `.asi` dessine le compteur et lit des données dans la mémoire du jeu. Il y écrit pour couper l'alerte de portière ouverte, puis la remettre, et pour cacher ou remplacer les affichages du jeu quand le cockpit est affiché. Le script lit la voiture et gère les touches, les modes et les réglages. Rien n'est envoyé par Internet.

## GTA VI files / Fichiers de GTA VI

No game file is in this repository. The published `virtualcockpit_carte.bin` contains elements taken from the game: terrain relief, building heights, map icons and contact portraits.

Aucun fichier du jeu dans ce dépôt. Le fichier publié `virtualcockpit_carte.bin` contient des éléments tirés du jeu : relief, hauteur des immeubles, icônes de la carte et portraits des contacts.

## Credits / Crédits

VISE, by letilav0 (MIT): `mtx-connect/vise.h`, `virtual-cockpit/vise_gameui.hpp`. Text: `licences/LICENSE-VISE.txt`.

Unofficial fan project, not affiliated with Rockstar Games or Take-Two Interactive.
