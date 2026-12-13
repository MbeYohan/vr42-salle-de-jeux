# Décisions

## Semaine 2 (7 au 13 décembre 2026)

### Construire avec llvm-mingw plutôt qu'avec NKCode

Choix : Jenga 2.12.1 et llvm-mingw 18.1.8, sans NKCode. Décidé par Yohan Mbe le 13 décembre.

Problème : le kit R3D 1.1.0 ne se lie qu'avec clang 18 et libc++, et demande Jenga 2.12.0 ou plus. La machine de Yohan avait Jenga 2.9.0 et pas de compilateur qui convienne. Le clang de MSYS2 présent sur la machine (clang 22.1.8, `C:\msys64\clang64`) échoue à l'édition de liens : `duplicate symbol: std::__1::bad_function_call::~bad_function_call()`, défini à la fois dans `NKGLSlang.lib` et dans le `libc++.a` de MSYS2.

Option A : installer NKCode 1.7.2, l'éditeur du cours, qui embarque Jenga et le bon compilateur.

Option B : garder l'éditeur actuel (Antigravity), mettre Jenga à jour et installer seulement llvm-mingw 18, que le LISEZMOI du kit accepte à la place du compilateur de NKCode (section 7).

Raison : l'option B installe le minimum et garde l'outil que Yohan connaît. Le kit et le build ne dépendent pas de l'éditeur. Le prix : `vr42.jenga` doit imposer la chaîne avec `usetoolchain("llvm-mingw")`, et chaque machine doit définir `LLVM_MINGW_BIN`.

Ce qui peut mentir : si `LLVM_MINGW_BIN` manque dans le terminal (par exemple un terminal ouvert avant le `setx`), Jenga ne trouve pas llvm-mingw et reprend le clang de MSYS2 sans le dire. L'erreur `duplicate symbol` revient alors. Le compilateur réellement utilisé se lit dans `Build/Obj/Release-Windows/VR42/chaine.jenga_chaine`.

### Juger la prédiction à l'instant qu'elle vise, pas à l'image suivante

Choix : chaque pose prédite est gardée avec son instant visé, et comparée à l'orientation mesurée à la première image qui suit cet instant. Décidé par Yohan Mbe le 13 décembre.

Problème : le simulateur NKXR prédit la pose pour 13.888 ms plus loin, la période de ses 72 Hz annoncés. L'écran de Yohan tourne à 144 Hz, une image toutes les 6.944 ms. Comparer la prédiction à l'image suivante la juge une image trop tôt.

Option A : comparer à l'image suivante, comme l'exercice 5 du sprint 7. Simple, une seule pose gardée.

Option B : garder les prédictions en attente avec leur instant visé, et ne les juger qu'une fois cet instant passé.

Raison : avec l'option A, la prédiction paraissait pire que rien, 5.988e-01 degré avec contre 4.167e-01 sans, sur un essai de 300 images. Avec l'option B, elle retire 60.3 % de l'erreur (MESURES.md). L'option A ne mesurait pas la prédiction, elle mesurait l'écart entre deux cadences. Le prix : une liste de prédictions en attente, et un retard de jugement d'environ 3.6 ms après l'instant visé, qui ajoute un peu d'erreur aux deux colonnes.
