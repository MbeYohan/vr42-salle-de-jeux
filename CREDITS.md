# Crédits

Tout ce que l'équipe n'a pas fait elle-même, avec sa source.

| Élément | Source | Auteur / licence | Où dans le dépôt | Utilisation |
|---------|--------|------------------|------------------|-------------|
| Kit R3D 1.1.0 (NKXR, NKRenderer, NKRHI, NKAudio) | github.com/Rihen-Universe/Nkentseu-Kits, release r3d-v1.1.0 | Rihen | non recopié, posé dans Kits/R3D sur chaque machine | moteur |
| Compilateur llvm-mingw 20240619 (clang 18.1.8, libc++) | github.com/mstorsjo/llvm-mingw | Martin Storsjö, licences LLVM | non recopié | construit le projet, le kit l'exige |
| Boucle NKXR et NKRenderer de src/main.cpp (projection par oeil, découpe des segments) | exemple Exemples/MonProjetVR du kit R3D 1.1.0 | Rihen | src/main.cpp | point de départ, repris puis modifié |
| Argument --ipd, vérification de la distance entre les yeux, choix de la chaîne llvm-mingw dans vr42.jenga | écrits avec Claude Code (Anthropic) | outil | src/main.cpp, vr42.jenga | relus et lancés par Yohan Mbe |
| Images d'une salle de jeux (tables de jeu, plan coté, photos avec mètre ruban) | générées par Gemini | outil | absentes du dépôt | aucune : ce ne sont ni des photos ni des relevés, leurs cotes ne sont pas utilisées |
| Photos d'une salle de jeux « Fun Center » | trouvées sur internet | auteur inconnu | absentes du dépôt | aucune : ce ne sont pas nos photos |
