Application VR, jouable dans le simulateur, qui rebâtit à l'échelle 1 une salle de jeux de quartier mesurée par l'équipe.
Elle forme une nouvelle personne à l'ouverture : prendre le matériel là où il est rangé et le poser aux postes de la salle.
Projet ANI-IA-5089, École nationale supérieure polytechnique de Yaoundé, décembre 2026 à janvier 2027, en C++ sur Nkentseu, construit avec Jenga.

## Construire

Il faut :
- le kit R3D 1.1.0, décompressé dans `Kits/R3D` (on doit avoir `Kits/R3D/R3D.jenga`) : https://github.com/Rihen-Universe/Nkentseu-Kits/releases/tag/r3d-v1.1.0
- Jenga 2.12.0 ou plus récent ;
- le compilateur llvm-mingw 18 (clang 18, libc++), désigné par la variable `LLVM_MINGW_BIN`, par exemple `D:\outils\llvm-mingw-20240619-ucrt-x86_64\bin`.

```
jenga build --config Release
```

`vr42.jenga` impose la chaîne llvm-mingw. Avec un autre compilateur, l'édition de liens échoue sur `duplicate symbol: std::__1::bad_function_call`.

## Lancer

```
.\Build\Bin\Release-Windows\VR42\VR42.exe --ipd 0.063
```

Souris : la tête. ZQSD : se déplacer, les murs et les meubles arrêtent le joueur. E tenue : viser un point du sol, E lâchée : y sauter si le disque est vert. Clic droit : prendre la manette ou la télécommande visée, puis la poser. Clic gauche, télécommande en main : allumer ou éteindre l'appareil entouré ou peint en jaune, celui qu'on regarde. La noire, sur le comptoir, commande les télés. La blanche, au mur derrière le comptoir, commande les climatiseurs et se raccroche à son support, bleu quand il est vide. La souris reste dans la fenêtre : Échap la libère, un clic la reprend. F5 enregistre la place des objets et les appareils allumés dans `data/arrangement.json`, F9 les remet : un son aigu si c'est fait, grave si c'est refusé, avec la raison au journal. `--ipd` donne l'écart entre les yeux en mètres. Un panneau au-dessus de chaque poste donne le temps payé restant. Main vide, un clic gauche sur le panneau entouré en jaune lance le chrono, un second l'arrête et le remet au départ. Il sonne à la fin. Les durées, en secondes, sont dans `data/postes.txt`. L'API graphique se choisit avec `NK_GFX_BACKEND` (`dx11`, `vulkan`). `--validation` écrit au journal les fautes graphiques que trouve le pilote, s'il a sa couche de validation. Le journal est écrit dans `logs/`.

## Chercher les erreurs graphiques

En DirectX 11, `--validation` suffit. En Vulkan, il faut le SDK Vulkan de LunarG. S'il est copié sans être enregistré dans Windows, on donne son dossier au programme :

```
$env:NK_GFX_BACKEND="vulkan"
$env:VK_ADD_LAYER_PATH="D:\outils\VulkanSDK\Bin"
$env:VK_LAYER_ENABLE_MESSAGE_LIMIT="false"
$env:VK_LAYER_DUPLICATE_MESSAGE_LIMIT="1000000"
.\Build\Bin\Release-Windows\VR42\VR42.exe --validation --images 100
```

Les erreurs sont les lignes `[ERR]` du dernier fichier de `logs/`. Il en reste 10 par image en Vulkan et 12 en DirectX 11, voir MESURES.md. Fermer ensuite ce terminal, pour ne pas ralentir les mesures.

## L'étude

```
python etude/passation.py P1
```

Ce script mène la passation d'une personne : les questions, puis pour chaque mode l'entraînement, l'essai et la note d'inconfort. Avec `P9`, c'est une répétition : tout s'écrit dans `logs/repetition`. Il faut Python 3, sans rien installer d'autre. Il lance ces deux commandes, qui marchent aussi seules :

```
.\Build\Bin\Release-Windows\VR42\VR42.exe --entrainement --mode continu
.\Build\Bin\Release-Windows\VR42\VR42.exe --etude P1 --essai 1 --mode continu
```

Pendant un essai, 4 clients sont assis dans la salle. `--joueurs` les montre aussi hors de l'étude. La première commande ouvre une pièce vide pendant 1 minute. La seconde lance un essai chronométré et ajoute sa ligne à `etude/essais.csv`. Un essai déjà fait est refusé. `--mode saut` fait la même chose avec le saut. Le chemin de la personne est écrit dans `etude/chemins/`. Les règles sont dans docs/PROTOCOLE.md.

## Vérifier

```
.\Build\Bin\Release-Windows\TestDeplacement\TestDeplacement.exe
.\Build\Bin\Release-Windows\TestSaisie\TestSaisie.exe
.\Build\Bin\Release-Windows\TestTemps\TestTemps.exe
.\Build\Bin\Release-Windows\TestSauvegarde\TestSauvegarde.exe
.\Build\Bin\Release-Windows\TestEtude\TestEtude.exe
.\Build\Bin\Release-Windows\TestSaut\TestSaut.exe
.\Build\Bin\Release-Windows\TestInterface\TestInterface.exe
python tests/passation_test.py
```

À lancer depuis la racine du dépôt. Le premier test cherche toutes les places accessibles depuis l'entrée, puis pousse le joueur dans tous les sens : il ne doit traverser aucun obstacle. Le deuxième prend les 4 manettes dans le tiroir, les pose à leur place, allume une télé et un climatiseur avec leur télécommande, puis essaie ce qui doit être refusé. Le troisième vérifie le temps payé, ses panneaux et ses bips. Le quatrième enregistre et recharge la salle, puis abîme le fichier de toutes les façons : il doit être refusé. Le cinquième vérifie le chrono, les collisions et la fin d'un essai de l'étude ; ses 4 lignes `[ERR]` sont des refus voulus. `TestSaut` vérifie le saut et le fichier du chemin. `TestInterface` vérifie le panneau lisible et le son placé. `passation_test.py` essaie le script de l'étude avec un faux programme.
