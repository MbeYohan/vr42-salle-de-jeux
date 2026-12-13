# Équipe

| Module | Responsable | Ce qu'il contient |
|---|---|---|
| src/piece | Yohan Mbe (22P005) | inventaire lu dans un fichier, salle dessinée aux cotes, mètre virtuel, sauvegarde de la pièce, docs/PIECE.md |
| src/interaction | Kenne Takoudjou Franck Manuel (24P817) | saisie et pose des 5 objets, vérification de la pose, déplacement continu et saut, chemin tracé |
| src/interface | partagé | panneau lisible, son placé |
| src/main.cpp | Yohan Mbe (22P005) | boucle du simulateur, deux yeux et IPD réglable, temps d'image, prédiction active ou non |

Répartition arrêtée le 13 décembre 2026.

src/interaction est le module le plus dense. Nous le faisons à deux, mais Kenne Takoudjou Franck Manuel en reste le responsable : il écrit ou relit chaque commit du module et sait l'expliquer seul. Quand l'un de nous écrit dans le module de l'autre, le commit porte son nom.

La frontière entre les deux modules : src/piece fournit les obstacles de la salle (murs, meubles, joueurs assis) sous forme de boîtes. src/interaction les reçoit et la fonction `PositionLibre` dit si une position est permise. Les deux déplacements passent par elle.

La part de chacun dans src/interface est ajoutée ici au jalon où le travail commence.
