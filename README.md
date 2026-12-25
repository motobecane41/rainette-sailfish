# Rainette

Jeu d'arcade en portrait pour Sailfish OS, écrit en C++14 avec SDL2 et OpenGL ES 2.

Utilise le joystick à gauche ou le bouton SAUT pour avancer. Sur le terrain, touche pour avancer ou glisse dans la direction voulue.
La pause est en haut à gauche. La croix en haut à droite quitte le jeu et revient à Arcade si tu as lancé Rainette depuis Arcade.
Sur la rivière, vise un tronc et saute avant de dériver hors du cadre.
Les feux clignotent à l'approche du train. Chaque nouvelle rangée vaut un point.
Atterrir au centre d'une nouvelle berge rapporte cinq points de bonus.
Tu as trois vies et tu repars de la dernière berge atteinte.

Le bouton en haut à droite met le jeu en pause. Touche pour reprendre ou relancer
après la dernière vie. Au clavier, utilise les flèches, Espace et Échap.

## Compilation

- `make test` vérifie les règles sans écran.
- `make` compile avec les en-têtes SDL2 et GLES2.
- `sfdk build` produit le paquet dans RPMS pour la cible configurée.

## Installation avec Arcade

Dans **Gérer les apps → Ajouter une app**, saisis `motobecane41/rainette-sailfish`.
Touche **Rechercher les jeux**, sélectionne **Rainette**, puis touche **Installer**.
La version 1.0-2 cible Sailfish OS 5.1 sur aarch64.

<img src="apercu.png" width="270" alt="Rainette sur la berge face à la route et à la rivière">

## Licence

GPL version 3 ou ultérieure. Voir [LICENSE](LICENSE).
