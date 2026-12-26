# Crédits

Tout ce que l'équipe n'a pas fait elle-même, avec sa source.

| Élément | Source | Auteur / licence | Où dans le dépôt | Utilisation |
|---------|--------|------------------|------------------|-------------|
| Kit R3D 1.1.0 (NKXR, NKRenderer, NKRHI, NKAudio) | github.com/Rihen-Universe/Nkentseu-Kits, release r3d-v1.1.0 | Rihen | non recopié, posé dans Kits/R3D sur chaque machine | moteur |
| Compilateur llvm-mingw 20240619 (clang 18.1.8, libc++) | github.com/mstorsjo/llvm-mingw | Martin Storsjö, licences LLVM | non recopié | construit le projet, le kit l'exige |
| Boucle NKXR et NKRenderer de src/main.cpp (projection par oeil, découpe des segments) | exemple Exemples/MonProjetVR du kit R3D 1.1.0 | Rihen | src/main.cpp | point de départ, repris puis modifié |
| Argument --ipd, vérification de la distance entre les yeux, choix de la chaîne llvm-mingw dans vr42.jenga, panneau de consignes (taille des lettres, perspective, découpe par oeil), branchement du son placé | écrits avec Claude Code (Anthropic) | outil | src/main.cpp, vr42.jenga | relus et lancés par Yohan Mbe |
| Rédaction de MESURES.md, DECISIONS.md, EQUIPE.md, docs/PROTOCOLE.md et journal/22P005.md, à partir de mes mesures, de mes journaux et de mes choix | écrite avec Claude Code (Anthropic) | outil | MESURES.md, DECISIONS.md, EQUIPE.md, docs/PROTOCOLE.md, journal/22P005.md | relue par Yohan Mbe, les chiffres viennent des journaux de ma machine |
| Rédaction de docs/PIECE.md, dessin du plan coté et calcul des positions sur photo, à partir de mes mesures, de mon croquis et de mes photos | faits avec Claude Code (Anthropic) | outil | docs/PIECE.md, docs/images/plan-salle.png | la pièce mesurée |
| Dimensions de la manette DualSense | psu.com/news/dualsense-wireless-controller-specifications-guide | PlayStation Universe | docs/PIECE.md | taille des manettes dans la scène |
| Module src/piece (lecture de l'inventaire, mètre virtuel), dessin de la salle dans src/main.cpp, rendu plein avec lumière peinte (src/piece/rendu.cpp, repris de mon exercice 9 du sprint 6), mesure de son coût, mise en forme de data/salle.txt à partir de docs/PIECE.md, positions calculées sur mes photos et comparaison de la scène avec elles | écrits avec Claude Code (Anthropic) | outil | src/piece, src/main.cpp, data/salle.txt | la salle aux cotes dans le simulateur |
| Module src/interaction (déplacement et `PositionLibre`), liste des obstacles dans src/piece, branchement dans src/main.cpp, tests/deplacement_test.cpp, carte des places permises | écrits avec Claude Code (Anthropic) | outil | src/interaction, src/piece, src/main.cpp, tests, vr42.jenga, docs/images/places-permises.png | le joueur ne traverse plus les murs ni les meubles |
| Saisie des manettes (src/interaction/saisie), solides et tiroir dans src/piece, télécommandes des télés et des climatiseurs, support mural, dessin de la manette et des télécommandes, branchement de la main et souris gardée dans la fenêtre dans src/main.cpp, tests/saisie_test.cpp | écrits avec Claude Code (Anthropic) | outil | src/interaction, src/piece, src/main.cpp, tests, data/salle.txt, vr42.jenga | prendre une manette dans le tiroir et la poser sous une télé |
