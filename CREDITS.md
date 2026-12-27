# Crédits

Tout ce que l'équipe n'a pas fait elle-même, avec sa source.

| Élément | Source | Auteur / licence | Où dans le dépôt | Utilisation |
|---------|--------|------------------|------------------|-------------|
| Kit R3D 1.1.0 (NKXR, NKRenderer, NKRHI, NKAudio) | github.com/Rihen-Universe/Nkentseu-Kits, release r3d-v1.1.0 | Rihen | non recopié, posé dans Kits/R3D sur chaque machine | moteur |
| Compilateur llvm-mingw 20240619 (clang 18.1.8, libc++) | github.com/mstorsjo/llvm-mingw | Martin Storsjö, licences LLVM | non recopié | construit le projet, le kit l'exige |
| Boucle NKXR et NKRenderer de src/main.cpp (projection par oeil, découpe des segments) | exemple Exemples/MonProjetVR du kit R3D 1.1.0 | Rihen | src/main.cpp | point de départ, repris puis modifié |
| Argument --ipd, vérification de la distance entre les yeux, choix de la chaîne llvm-mingw dans vr42.jenga, panneau de consignes (taille des lettres, perspective, découpe par oeil), branchement du son placé | écrits avec Claude Code (Anthropic) | outil | src/main.cpp, vr42.jenga | relus et lancés par Yohan Mbe |
| Rédaction de MESURES.md, DECISIONS.md, EQUIPE.md, docs/PROTOCOLE.md et journal/22P005.md, à partir de mes mesures, de mes journaux et de mes choix | écrite avec Claude Code (Anthropic) | outil | MESURES.md, DECISIONS.md, EQUIPE.md, docs/PROTOCOLE.md, journal/22P005.md | relue par Yohan Mbe, les chiffres viennent des journaux de ma machine |
| Aide sur src/interface (panneau.h, son.h), son test tests/interface_test.cpp, et ma partie S4 de src/main.cpp (options --un-oeil et --sans-cache, EcrireLigne optimisée, série « temps de dessin seul »), rédaction de la section S4 de MESURES.md et de mon journal | écrits avec Claude (Anthropic) | outil | src/interface, tests/interface_test.cpp, src/main.cpp, MESURES.md, journal/24P817.md | relus, compilés et mesurés par moi (24P817) ; les chiffres viennent de mes exécutions |