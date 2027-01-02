# Mesures

Chaque chiffre avec sa machine, sa méthode et sa date.

## Temps d'image, Yohan Mbe

Médiane 6.941 ms sur 9878 images. C'est la période de l'écran à 144 Hz (1000 / 144 = 6.944 ms) : la synchronisation verticale cadence la boucle, et ce chiffre ne dit pas encore ce que coûte le rendu.

Machine : Acer Nitro AN515-57, Intel Core i7-11800H à 2.30 GHz, 16 Go de mémoire à 3200 MT/s, Intel UHD Graphics (128 Mo, carte intégrée), écran à 144 Hz, Windows 11.

Programme : VR42 du commit 21e6273, construit en Release par llvm-mingw 18.1.8 avec le kit R3D 1.1.0. API Vulkan, choisie seule par le moteur. Simulateur NKXR, IPD 0.063 m.

Méthode : un `NkChrono` (NKTime) remis à zéro à la fin de chaque tour de boucle donne la durée de chaque image. Les 30 premières images sont écartées, elles compilent les nuanceurs. Médiane : élément (n-1)/2 de la liste triée. Centile 99 : élément (n-1)*99/100. Pendant environ 1 minute, j'ai tourné la tête à la souris et marché au clavier, puis j'ai fermé la fenêtre.

Date : 13 décembre 2026, 01 h 11, journal `logs/app_2026-12-13_011143_11116.log`.

Sortie telle quelle :

```
[2026-12-13 01:11:43.752] [INF] [default] [NkVulkanDevice.cpp:485 in Initialize] -> [NkRHI_VK] carte retenue : Intel(R) UHD Graphics (integree, 1 carte(s) vue(s) ; NK_GPU pour en choisir une autre)
[2026-12-13 01:11:43.883] [INF] [default] [main.cpp:229 in nkmain] -> [VR42] API graphique : Vulkan ; systeme XR : NKXR Simulator ; IPD demande : 0.0630 m
[2026-12-13 01:12:52.891] [INF] [default] [main.cpp:296 in nkmain] -> [VR42] 9908 images, vues localisees : 9908
[2026-12-13 01:12:52.892] [INF] [default] [main.cpp:298 in nkmain] -> [VR42] ecart max entre IPD demande et distance des yeux : 5.960e-07 m
[2026-12-13 01:12:52.892] [INF] [default] [main.cpp:148 in AfficherTempsImage] -> [VR42] temps d'image sur 9878 images (les 30 premieres ecartees) :
[2026-12-13 01:12:52.892] [INF] [default] [main.cpp:150 in AfficherTempsImage] -> [VR42]   moyenne 6.944 ms, mediane 6.941 ms, centile 99 7.529 ms, pire 9.027 ms (image 997)
[2026-12-13 01:12:52.892] [INF] [default] [main.cpp:162 in AfficherTempsImage] -> [VR42]   0 images lentes (plus de 2 fois la mediane)
```

Ce que j'ai vérifié :
- Écart entre la médiane et la période de l'écran : 6.941 - 6.944 = -3.4e-03 ms. La boucle suit l'écran à 144 Hz.
- Le simulateur annonce 72 Hz par défaut (`NK_XR_SIM_HZ`, en-tête `NkXrSimulatorBackend.h`), soit 13.9 ms par image. La boucle tourne deux fois plus vite. J'en déduis que `WaitFrame` du simulateur n'impose pas sa cadence et que l'écran la donne. Je ne l'ai pas lu dans le code du simulateur, qui n'est pas dans le kit.
- Contrôle par l'horloge du journal : de 01:11:43.883 à 01:12:52.891, il s'écoule 69.008 s pour 9908 images, soit 69.008 / 9908 = 6.965 ms par image, chauffe comprise. Cohérent avec la moyenne de 6.944 ms.
- Aucune image lente sur 9878 : la pire, 9.027 ms (image 997), reste sous 2 fois la médiane.
- La distance entre les deux yeux reste égale à l'IPD à 5.960e-07 m près. C'est l'arrondi des `float32` : loin de l'origine de la scène, le pas représentable grandit avec la position, et j'ai marché.

Ce que la mesure ne dit pas : avec la synchronisation verticale, une image qui coûte 1 ms et une image qui coûte 6 ms durent toutes deux 6.944 ms. Pour comparer au budget du cours (à 72 Hz, 13.9 - 8 = 5.9 ms pour le code), il faut mesurer le temps de travail de l'image, sans l'attente de l'écran. Règle générale : un temps d'image égal à la période de l'écran mesure l'écran, pas le programme.

## Prédiction active et inactive, Yohan Mbe

La prédiction retire 60 % de l'erreur d'orientation moyenne et ne coûte rien de mesurable : 1.603e-01 degré avec, 4.042e-01 degré sans, sur les mêmes 6052 images. Le temps d'image ne bouge pas : 6.944 ms dans les deux cas.

Machine : la même que plus haut. Programme : VR42 du commit d9b8d3d, Release, Vulkan, simulateur NKXR sans latence ajoutée. Date : 13 décembre 2026, 01 h 37 et 01 h 38, journaux `logs/app_2026-12-13_013724_28944.log` (image dessinée avec prédiction) et `logs/app_2026-12-13_013807_11000.log` (lancé avec `--sans-prediction`).

Méthode : à chaque image, le programme demande deux poses au simulateur. La première est celle de maintenant (`NkXrSession::Now()`), la seconde celle prédite pour l'instant où l'image sera vue (`predictedDisplayTime`). Il garde les deux avec cet instant. Quand l'instant est passé, il mesure l'angle entre chacune et l'orientation mesurée alors. L'angle se calcule par `2 atan2(|partie vectorielle|, |w|)` de la rotation `conj(a) * b`. Avec `acos` du produit scalaire, un angle de moins de 0.05 degré s'arrondit à zéro en `float32`. Le temps de travail va de la fin de `WaitFrame` jusqu'à `Present`, sans l'attente de `BeginFrame`. Pendant environ 1 minute par essai, j'ai tourné la tête à la souris, avec des gestes lents et rapides.

Sortie telle quelle, image dessinée avec prédiction :

```
[VR42] API graphique : Vulkan ; systeme XR : NKXR Simulator ; IPD demande : 0.0630 m ; image dessinee avec prediction
[VR42] 6055 images, vues localisees : 6055
[VR42] ecart max entre IPD demande et distance des yeux : 4.023e-07 m
[VR42] temps d'image sur 6025 images (les 30 premieres ecartees) :
[VR42]   moyenne 6.944 ms, mediane 6.935 ms, centile 99 7.550 ms, pire 8.180 ms (image 3062)
[VR42]   0 images lentes (plus de 2 fois la mediane)
[VR42] temps de travail (sans l'attente de l'ecran) sur 6025 images (les 30 premieres ecartees) :
[VR42]   moyenne 0.015 ms, mediane 0.014 ms, centile 99 0.033 ms, pire 0.083 ms (image 4097)
[VR42]   157 images lentes (plus de 2 fois la mediane)
[VR42] prediction : la pose est demandee en moyenne 13.888 ms dans le futur
[VR42] erreur d'orientation a l'instant vise (jugee en moyenne 3.581 ms apres cet instant) :
[VR42]   avec prediction : moyenne 1.603e-01 deg, mediane 1.067e-06 deg, max 7.738e+00 deg, sur 6052 images
[VR42]   sans prediction : moyenne 4.042e-01 deg, mediane 1.067e-06 deg, max 9.122e+00 deg, sur 6052 images
```

Sortie telle quelle, image dessinée sans prédiction :

```
[VR42] API graphique : Vulkan ; systeme XR : NKXR Simulator ; IPD demande : 0.0630 m ; image dessinee sans prediction
[VR42] 6560 images, vues localisees : 6560
[VR42] ecart max entre IPD demande et distance des yeux : 6.780e-07 m
[VR42] temps d'image sur 6530 images (les 30 premieres ecartees) :
[VR42]   moyenne 6.944 ms, mediane 6.937 ms, centile 99 7.589 ms, pire 8.789 ms (image 3649)
[VR42]   0 images lentes (plus de 2 fois la mediane)
[VR42] temps de travail (sans l'attente de l'ecran) sur 6530 images (les 30 premieres ecartees) :
[VR42]   moyenne 0.016 ms, mediane 0.015 ms, centile 99 0.034 ms, pire 0.251 ms (image 3649)
[VR42]   205 images lentes (plus de 2 fois la mediane)
[VR42] prediction : la pose est demandee en moyenne 13.888 ms dans le futur
[VR42] erreur d'orientation a l'instant vise (jugee en moyenne 3.646 ms apres cet instant) :
[VR42]   avec prediction : moyenne 1.812e-01 deg, mediane 9.118e-07 deg, max 7.111e+00 deg, sur 6557 images
[VR42]   sans prediction : moyenne 4.645e-01 deg, mediane 9.118e-07 deg, max 7.448e+00 deg, sur 6557 images
```

Calculs :
- Premier essai : 1.603e-01 / 4.042e-01 = 0.397, la prédiction garde 39.7 % de l'erreur et en retire 60.3 %.
- Second essai : 1.812e-01 / 4.645e-01 = 0.390, elle en retire 61.0 %.
- Temps de travail : 0.015 ms avec, 0.016 ms sans. Les deux appels à `LocateViews` par image ne se voient pas.

Ce que j'ai vérifié :
- Les deux erreurs sont mesurées dans les deux essais, sur les mêmes images et le même geste. `--sans-prediction` ne change que la pose dessinée, pas la mesure : les deux essais donnent le même rapport, à 0.7 point près.
- La médiane, de l'ordre de 1e-06 degré, vient des images où la tête ne bouge pas. C'est l'arrondi des `float32`, pas une erreur de prédiction. La moyenne mélange ces images immobiles et les gestes : elle sous-estime l'erreur pendant un geste.
- Le maximum reste fort avec prédiction : 7.738 degrés contre 9.122. Explication probable, non vérifiée image par image : au début d'un geste rapide, la vitesse connue est encore nulle, et la prédiction, qui suppose la vitesse constante, ne peut pas deviner le départ.

Ce que la mesure ne dit pas : la vraie pose est inconnue, on la remplace par la pose mesurée après coup, jugée en moyenne 3.6 ms après l'instant visé. Ce retard ajoute de l'erreur aux deux colonnes. Le temps de travail ne compte que le processeur : le dessin sur la carte graphique se fait ensuite et n'est pas mesuré. Règle générale : une prédiction se juge à l'instant qu'elle vise, pas à l'image suivante. Ici, la juger une image trop tôt la faisait paraître pire que rien : 5.988e-01 degré avec contre 4.167e-01 sans, dans un essai de 300 images lancé avec la première version du code, avant la correction.

## Prédiction avec 20 ms de latence simulée, Yohan Mbe

Avec 20 ms de latence, la prédiction ne retire plus que 31 % de l'erreur moyenne : 2.136e+00 degrés avec, 3.081e+00 sans, sur 9941 images.

Machine : la même. Programme : VR42 du commit 11a139b, Release, Vulkan, lancé avec `NK_XR_SIM_LATENCY_MS=20`. Date : 13 décembre 2026, 01 h 43, journal `logs/app_2026-12-13_014340_6376.log`. Méthode : celle de la section précédente, environ 1 minute de gestes de tête à la souris.

Sortie telle quelle :

```
[VR42] API graphique : Vulkan ; systeme XR : NKXR Simulator ; IPD demande : 0.0630 m ; image dessinee avec prediction
[VR42] simulateur : latence 20.0 ms, cadence annoncee 72.0 Hz
[VR42] 9944 images, vues localisees : 9944
[VR42] ecart max entre IPD demande et distance des yeux : 2.980e-08 m
[VR42] temps d'image sur 9914 images (les 30 premieres ecartees) :
[VR42]   moyenne 6.944 ms, mediane 6.937 ms, centile 99 7.591 ms, pire 21.977 ms (image 8343)
[VR42]   1 images lentes (plus de 2 fois la mediane)
[VR42] temps de travail (sans l'attente de l'ecran) sur 9914 images (les 30 premieres ecartees) :
[VR42]   moyenne 0.016 ms, mediane 0.015 ms, centile 99 0.034 ms, pire 0.310 ms (image 5574)
[VR42]   312 images lentes (plus de 2 fois la mediane)
[VR42] prediction : la pose est demandee en moyenne 13.888 ms dans le futur
[VR42] erreur d'orientation a l'instant vise (jugee en moyenne 3.596 ms apres cet instant) :
[VR42]   avec prediction : moyenne 2.136e+00 deg, mediane 9.030e-01 deg, max 4.181e+01 deg, sur 9941 images
[VR42]   sans prediction : moyenne 3.081e+00 deg, mediane 1.538e+00 deg, max 4.181e+01 deg, sur 9941 images
```

Calcul : 2.136e+00 / 3.081e+00 = 0.693, la prédiction retire 30.7 % de l'erreur, contre 60.3 % sans latence.

Ce que j'ai vérifié :
- La latence est bien active : le journal l'écrit (`latence 20.0 ms`).
- La médiane n'est plus proche de zéro (9.030e-01 degré) : la tête a bougé pendant la plus grande partie de l'essai.
- Le maximum, 4.181e+01 degrés, est le même dans les deux colonnes : sur cette image, la prédiction n'a rien changé. Une seule image le porte, je ne l'ai pas isolée.
- Le temps d'image ne change pas avec la latence : 6.944 ms. La latence simulée vieillit la pose, elle ne ralentit pas la boucle.

Ce que la mesure ne dit pas : la pose de référence vient du même simulateur, avec la même latence de 20 ms. On ne compare donc pas à la vraie tête, seulement à ce que le simulateur rend plus tard. Les gestes ne sont pas les mêmes d'un essai à l'autre : on compare avec et sans prédiction à l'intérieur d'un essai, pas les essais entre eux. Pour rejouer le même geste, il faudrait un geste écrit dans le code, comme au sprint 7.

Hypothèse, à vérifier avec un geste écrit dans le code : la prédiction aide d'autant moins que la latence à rattraper dépasse l'horizon pour lequel elle prédit. Ici, elle prédit 13.888 ms plus loin, pour 20 ms de retard ajouté.

## Carte graphique

Le moteur n'a vu qu'une carte, l'Intel UHD Graphics. La carte dédiée de la machine, une NVIDIA GeForce RTX 3070 Laptop GPU, est présente sur le bus PCI avec son pilote 32.0.16.1074, mais Windows l'a arrêtée (code 43, `CM_PROB_FAILED_POST_START`, relevé le 13 décembre 2026 par `Get-PnpDevice`). Toutes les mesures de ce fichier sont faites sur la carte intégrée.

## Temps d'image, ma machine (24P817)

Mediane 16.567 ms sur 9265 images (moyenne 16.730 ms, centile 99 28.381 ms, pire 49.979 ms). C'est la periode d'un ecran a 60 Hz (1000 / 60 = 16.667 ms) a 0.100 ms pres : la synchronisation verticale cadence probablement la boucle, et ce chiffre ne dit pas ce que coute le rendu. Le temps de travail sans l'attente de l'ecran, lui, vaut 0.094 ms en mediane.

Machine : Lenovo 20M6S3Q000, Intel Core i7-8550U a 1.80 GHz (4 coeurs, 8 threads), 16 Go de memoire a 2400 MT/s, Intel UHD Graphics 620 (pilote 26.20.100.7812, 1 Go de memoire annoncee par Windows), ecran a 60 Hz en 1920 x 1080 (releve par Windows), Windows 11 Professionnel 10.0.26200.

Programme : VR42 du depot, construit en Release par llvm-mingw 20240619 avec le kit R3D 1.1.0, sans modification de ma part. API Vulkan, simulateur NKXR, IPD 0.063 m. Je n'ai pas releve le numero du commit.

Methode : le programme du depot calcule lui-meme les temps d'image (les 30 premieres images sont ecartees). Pendant environ 2 min 36 s (de 15:08:08 a 15:10:44, plus que la minute demandee), j'ai tourne la tete a la souris et marche au clavier, puis j'ai ferme la fenetre.

Date : 13 decembre 2026, 15 h 08, journal logs/app_2026-12-13_150808_19568.log.

Sortie telle quelle :

```
[2026-12-13 15:08:08.244] [INF] [default] [NkVulkanDevice.cpp:485 in Initialize] -> [NkRHI_VK] carte retenue : Intel(R) UHD Graphics 620 (integree, 1 carte(s) vue(s) ; NK_GPU pour en choisir une autre)
[2026-12-13 15:08:08.922] [INF] [default] [main.cpp:261 in nkmain] -> [VR42] API graphique : Vulkan ; systeme XR : NKXR Simulator ; IPD demande : 0.0630 m ; image dessinee avec prediction
[2026-12-13 15:08:08.922] [INF] [default] [main.cpp:266 in nkmain] -> [VR42] simulateur : latence 0.0 ms, cadence annoncee 72.0 Hz
[2026-12-13 15:10:44.529] [INF] [default] [main.cpp:367 in nkmain] -> [VR42] 9295 images, vues localisees : 9295
[2026-12-13 15:10:44.529] [INF] [default] [main.cpp:369 in nkmain] -> [VR42] ecart max entre IPD demande et distance des yeux : 1.490e-08 m
[2026-12-13 15:10:44.533] [INF] [default] [main.cpp:150 in AfficherTemps] -> [VR42] temps d'image sur 9265 images (les 30 premieres ecartees) :
[2026-12-13 15:10:44.533] [INF] [default] [main.cpp:152 in AfficherTemps] -> [VR42]   moyenne 16.730 ms, mediane 16.567 ms, centile 99 28.381 ms, pire 49.979 ms (image 1646)
[2026-12-13 15:10:44.533] [INF] [default] [main.cpp:160 in AfficherTemps] -> [VR42]   image lente : 1278 (33.643 ms)
[2026-12-13 15:10:44.533] [INF] [default] [main.cpp:160 in AfficherTemps] -> [VR42]   image lente : 1425 (39.772 ms)
[2026-12-13 15:10:44.533] [INF] [default] [main.cpp:160 in AfficherTemps] -> [VR42]   image lente : 1456 (33.282 ms)
[2026-12-13 15:10:44.534] [INF] [default] [main.cpp:160 in AfficherTemps] -> [VR42]   image lente : 1572 (35.241 ms)
[2026-12-13 15:10:44.534] [INF] [default] [main.cpp:160 in AfficherTemps] -> [VR42]   image lente : 1596 (35.269 ms)
[2026-12-13 15:10:44.534] [INF] [default] [main.cpp:160 in AfficherTemps] -> [VR42]   image lente : 1623 (38.387 ms)
[2026-12-13 15:10:44.534] [INF] [default] [main.cpp:160 in AfficherTemps] -> [VR42]   image lente : 1626 (36.670 ms)
[2026-12-13 15:10:44.534] [INF] [default] [main.cpp:160 in AfficherTemps] -> [VR42]   image lente : 1646 (49.979 ms)
[2026-12-13 15:10:44.534] [INF] [default] [main.cpp:160 in AfficherTemps] -> [VR42]   image lente : 2186 (36.626 ms)
[2026-12-13 15:10:44.534] [INF] [default] [main.cpp:160 in AfficherTemps] -> [VR42]   image lente : 2328 (38.823 ms)
[2026-12-13 15:10:44.534] [INF] [default] [main.cpp:160 in AfficherTemps] -> [VR42]   image lente : 2589 (33.233 ms)
[2026-12-13 15:10:44.534] [INF] [default] [main.cpp:160 in AfficherTemps] -> [VR42]   image lente : 2639 (38.392 ms)
[2026-12-13 15:10:44.534] [INF] [default] [main.cpp:160 in AfficherTemps] -> [VR42]   image lente : 3788 (35.572 ms)
[2026-12-13 15:10:44.534] [INF] [default] [main.cpp:160 in AfficherTemps] -> [VR42]   image lente : 3793 (35.889 ms)
[2026-12-13 15:10:44.534] [INF] [default] [main.cpp:160 in AfficherTemps] -> [VR42]   image lente : 5008 (34.657 ms)
[2026-12-13 15:10:44.534] [INF] [default] [main.cpp:160 in AfficherTemps] -> [VR42]   image lente : 5060 (35.964 ms)
[2026-12-13 15:10:44.534] [INF] [default] [main.cpp:160 in AfficherTemps] -> [VR42]   image lente : 5377 (33.663 ms)
[2026-12-13 15:10:44.534] [INF] [default] [main.cpp:160 in AfficherTemps] -> [VR42]   image lente : 5409 (33.901 ms)
[2026-12-13 15:10:44.535] [INF] [default] [main.cpp:160 in AfficherTemps] -> [VR42]   image lente : 5415 (41.610 ms)
[2026-12-13 15:10:44.535] [INF] [default] [main.cpp:160 in AfficherTemps] -> [VR42]   image lente : 5990 (34.789 ms)
[2026-12-13 15:10:44.535] [INF] [default] [main.cpp:164 in AfficherTemps] -> [VR42]   25 images lentes (plus de 2 fois la mediane)
[2026-12-13 15:10:44.538] [INF] [default] [main.cpp:150 in AfficherTemps] -> [VR42] temps de travail (sans l'attente de l'ecran) sur 9265 images (les 30 premieres ecartees) :
[2026-12-13 15:10:44.538] [INF] [default] [main.cpp:152 in AfficherTemps] -> [VR42]   moyenne 0.108 ms, mediane 0.094 ms, centile 99 0.373 ms, pire 4.655 ms (image 8253)
[2026-12-13 15:10:44.538] [INF] [default] [main.cpp:160 in AfficherTemps] -> [VR42]   image lente : 38 (0.193 ms)
[2026-12-13 15:10:44.538] [INF] [default] [main.cpp:160 in AfficherTemps] -> [VR42]   image lente : 39 (0.327 ms)
[2026-12-13 15:10:44.538] [INF] [default] [main.cpp:160 in AfficherTemps] -> [VR42]   image lente : 40 (0.199 ms)
[2026-12-13 15:10:44.538] [INF] [default] [main.cpp:160 in AfficherTemps] -> [VR42]   image lente : 61 (0.342 ms)
[2026-12-13 15:10:44.538] [INF] [default] [main.cpp:160 in AfficherTemps] -> [VR42]   image lente : 65 (0.193 ms)
[2026-12-13 15:10:44.538] [INF] [default] [main.cpp:160 in AfficherTemps] -> [VR42]   image lente : 66 (0.382 ms)
[2026-12-13 15:10:44.538] [INF] [default] [main.cpp:160 in AfficherTemps] -> [VR42]   image lente : 68 (0.238 ms)
[2026-12-13 15:10:44.538] [INF] [default] [main.cpp:160 in AfficherTemps] -> [VR42]   image lente : 77 (0.252 ms)
[2026-12-13 15:10:44.538] [INF] [default] [main.cpp:160 in AfficherTemps] -> [VR42]   image lente : 79 (0.193 ms)
[2026-12-13 15:10:44.538] [INF] [default] [main.cpp:160 in AfficherTemps] -> [VR42]   image lente : 84 (0.191 ms)
[2026-12-13 15:10:44.538] [INF] [default] [main.cpp:160 in AfficherTemps] -> [VR42]   image lente : 88 (0.412 ms)
[2026-12-13 15:10:44.538] [INF] [default] [main.cpp:160 in AfficherTemps] -> [VR42]   image lente : 89 (0.226 ms)
[2026-12-13 15:10:44.538] [INF] [default] [main.cpp:160 in AfficherTemps] -> [VR42]   image lente : 90 (0.372 ms)
[2026-12-13 15:10:44.538] [INF] [default] [main.cpp:160 in AfficherTemps] -> [VR42]   image lente : 99 (0.260 ms)
[2026-12-13 15:10:44.538] [INF] [default] [main.cpp:160 in AfficherTemps] -> [VR42]   image lente : 113 (0.246 ms)
[2026-12-13 15:10:44.539] [INF] [default] [main.cpp:160 in AfficherTemps] -> [VR42]   image lente : 121 (0.198 ms)
[2026-12-13 15:10:44.539] [INF] [default] [main.cpp:160 in AfficherTemps] -> [VR42]   image lente : 149 (0.240 ms)
[2026-12-13 15:10:44.539] [INF] [default] [main.cpp:160 in AfficherTemps] -> [VR42]   image lente : 150 (0.189 ms)
[2026-12-13 15:10:44.539] [INF] [default] [main.cpp:160 in AfficherTemps] -> [VR42]   image lente : 156 (0.192 ms)
[2026-12-13 15:10:44.539] [INF] [default] [main.cpp:160 in AfficherTemps] -> [VR42]   image lente : 157 (0.244 ms)
[2026-12-13 15:10:44.539] [INF] [default] [main.cpp:164 in AfficherTemps] -> [VR42]   874 images lentes (plus de 2 fois la mediane)
[2026-12-13 15:10:44.539] [INF] [default] [main.cpp:375 in nkmain] -> [VR42] prediction : la pose est demandee en moyenne 13.880 ms dans le futur
[2026-12-13 15:10:44.539] [INF] [default] [main.cpp:381 in nkmain] -> [VR42] erreur d'orientation a l'instant vise (jugee en moyenne 5.914 ms apres cet instant) :
[2026-12-13 15:10:44.540] [INF] [default] [main.cpp:184 in AfficherErreur] -> [VR42]   avec prediction : moyenne 2.687e-01 deg, mediane 2.134e-07 deg, max 2.612e+01 deg, sur 9294 images
[2026-12-13 15:10:44.543] [INF] [default] [main.cpp:184 in AfficherErreur] -> [VR42]   sans prediction : moyenne 4.378e-01 deg, mediane 2.134e-07 deg, max 2.612e+01 deg, sur 9294 images
```

Ce que j'ai verifie :
- Ecart entre la mediane et la periode de l'ecran : 16.567 - 16.667 = -0.100 ms. La boucle suit l'ecran a 60 Hz, dont Windows donne la frequence (CurrentRefreshRate = 60).
- Controle par l'horloge du journal : de 15:08:08.922 a 15:10:44.529, il s'ecoule 155.607 s pour 9295 images, soit 155.607 / 9295 = 16.742 ms par image, chauffe comprise. Coherent avec la moyenne de 16.730 ms.
- Le simulateur annonce 72 Hz (13.9 ms par image) : la boucle tourne plus lentement que cette cadence, a 16.7 ms. Je ne sais pas pourquoi ; l'ecran a 60 Hz est mon hypothese, je ne l'ai pas verifiee dans le code du simulateur.
- Le journal du moteur montre un seul passage de rendu (Overlay2D) : la salle n'est pas encore dessinee. Le temps de travail de 0.094 ms ne mesure donc pas encore le cout du rendu de la salle.
- La distance entre les deux yeux reste egale a l'IPD a 1.490e-08 m pres. C'est l'arrondi des float32.
- Prediction : erreur d'orientation moyenne 2.687e-01 degre avec, 4.378e-01 sans, sur 9294 images. 0.2687 / 0.4378 = 0.614 : elle retire 38.6 % de l'erreur sur cet essai. Le maximum est le meme dans les deux colonnes, 26.12 degres. Je n'ai fait qu'un essai, avec mes propres gestes : je ne compare pas ce 38.6 % au chiffre de Yohan, dont les gestes ne sont pas les memes.

Ce que la mesure ne dit pas : avec la synchronisation verticale, une image qui coute 0.1 ms et une image qui coute 10 ms durent toutes deux 16.667 ms ; le temps d'image mesure l'ecran, pas le programme. 5 des 25 images lentes (33.2 a 33.9 ms) sont proches de deux periodes (33.3 ms) et la pire, 49.979 ms, de trois (50.0 ms). Mon hypothese, non verifiee, est que ce sont des images qui ont manque leur rafraichissement d'ecran ; je n'ai pas cherche ce qui les a retardees. Les 874 images dont le temps de travail depasse deux fois la mediane (0.188 ms) restent sous 4.655 ms : je ne les ai pas isolees.

Carte graphique : Windows ne voit que l'Intel UHD Graphics 620. Toutes les mesures de ma section sont faites sur cette carte.

## Deux backends, Vulkan et DirectX 11, Yohan Mbe

Correction du 28 décembre : la validation n'était pas active pendant cet essai. Une fois active, elle signale des erreurs sur les deux backends, voir la section « S4 : les deux backends avec la validation » à la fin de ce fichier.

Le programme tourne sur les deux backends et je ne vois pas de différence à l'écran : 3000 images en Vulkan, 3000 en DirectX 11. Le temps d'image est le même, 6.938 ms et 6.944 ms de médiane, la période de mon écran à 144 Hz. La différence est au démarrage : 0.180 s en Vulkan, 1.677 s en DirectX 11, pendant lesquelles la fenêtre reste noire.

Machine : la même (Acer Nitro AN515-57, carte Intel UHD Graphics). Programme : VR42 construit le 13 décembre à 01 h 43 depuis `src/main.cpp` du commit 11a139b, Release, simulateur NKXR sans latence ajoutée. Date : 13 décembre 2026, 21 h 02, journaux `logs/app_2026-12-13_210204_34628.log` (Vulkan) et `logs/app_2026-12-13_210232_31728.log` (DirectX 11).

Méthode : le backend se choisit avec la variable `NK_GFX_BACKEND`, lue par le kit au démarrage. Le programme s'arrête seul après 3000 images, environ 21 s. Pendant ce temps, j'ai tourné la tête à la souris et fait une capture d'écran de chaque fenêtre : la grille et le cube sont dessinés dans les deux yeux, sur les deux backends.

```
$env:NK_GFX_BACKEND="vulkan"; .\Build\Bin\Release-Windows\VR42\VR42.exe --images 3000
$env:NK_GFX_BACKEND="dx11"; .\Build\Bin\Release-Windows\VR42\VR42.exe --images 3000
```

Extrait du journal Vulkan, lignes recopiées sans changement :

```
[NkDeviceFactory] NK_GFX_BACKEND : Vulkan essaye en premier
[NkRHI_VK] carte retenue : Intel(R) UHD Graphics (integree, 1 carte(s) vue(s) ; NK_GPU pour en choisir une autre)
[NkDeviceFactory] CreateAutoDetect: API selectionnee = Vulkan
[VR42] API graphique : Vulkan ; systeme XR : NKXR Simulator ; IPD demande : 0.0630 m ; image dessinee avec prediction
[VR42] simulateur : latence 0.0 ms, cadence annoncee 72.0 Hz
[VR42] 3000 images, vues localisees : 3000
[VR42] ecart max entre IPD demande et distance des yeux : 1.118e-07 m
[VR42] temps d'image sur 2970 images (les 30 premieres ecartees) :
[VR42]   moyenne 6.944 ms, mediane 6.938 ms, centile 99 8.209 ms, pire 24.276 ms (image 1577)
[VR42]   2 images lentes (plus de 2 fois la mediane)
[VR42] temps de travail (sans l'attente de l'ecran) sur 2970 images (les 30 premieres ecartees) :
[VR42]   moyenne 0.016 ms, mediane 0.015 ms, centile 99 0.032 ms, pire 0.079 ms (image 867)
```

Extrait du journal DirectX 11, lignes recopiées sans changement :

```
[NkDeviceFactory] NK_GFX_BACKEND : DirectX 11 essaye en premier
[NkRHI_DX11] Initialise (958?472)
[NkDeviceFactory] CreateAutoDetect: API selectionnee = DirectX 11
[VR42] API graphique : DirectX 11 ; systeme XR : NKXR Simulator ; IPD demande : 0.0630 m ; image dessinee avec prediction
[VR42] simulateur : latence 0.0 ms, cadence annoncee 72.0 Hz
[VR42] 3000 images, vues localisees : 3000
[VR42] ecart max entre IPD demande et distance des yeux : 3.725e-08 m
[VR42] temps d'image sur 2970 images (les 30 premieres ecartees) :
[VR42]   moyenne 6.947 ms, mediane 6.944 ms, centile 99 7.140 ms, pire 13.564 ms (image 48)
[VR42]   0 images lentes (plus de 2 fois la mediane)
[VR42] temps de travail (sans l'attente de l'ecran) sur 2970 images (les 30 premieres ecartees) :
[VR42]   moyenne 0.014 ms, mediane 0.013 ms, centile 99 0.037 ms, pire 0.200 ms (image 945)
```

Ce que j'ai vérifié :
- Le backend demandé est bien celui utilisé. `NK_GFX_BACKEND` ne fait qu'essayer une API en premier : si elle échoue, le kit en prend une autre. La ligne `API selectionnee` du kit et la ligne `API graphique` de mon programme disent la même API dans les deux essais.
- Aucune ligne `[ERR]` ni `[WRN]` dans les deux journaux (compté avec `grep`).
- Contrôle par l'horloge du journal, de la ligne `API graphique` à la fin : en Vulkan, 20.811 s pour 3000 images, soit 6.937 ms par image ; en DirectX 11, 20.819 s, soit 6.940 ms.
- Démarrage, de la création de la session à la fin de l'initialisation du renderer : 0.180 s en Vulkan, 1.677 s en DirectX 11. Dans le journal DirectX 11, 1.616 s séparent deux lignes d'enregistrement du cache des nuanceurs de `Render2D`.
- Au premier essai DirectX 11, je ne voyais d'abord rien. Deux causes possibles : la fenêtre noire du démarrage, ou une tête qui démarre tournée loin du cube. L'en-tête du simulateur (`NkXrSimulatorBackend.h`) met la tête à lacet 0 et tangage 0 au départ, face au cube. Pour trancher, j'ai relancé DirectX 11 avec la tête figée par `NK_XR_SIM_POSE="0,0,0,1.7,0"`, qui fait ignorer la souris (journal `logs/app_2026-12-13_221330_33924.log`, 22 h 13). La fenêtre est restée noire pendant le chargement, puis la grille et le cube sont apparus ensemble, droit devant, sans que je touche la souris. Le journal donne 1.319 s entre la création de la session (22:13:30.446) et la première image (22:13:31.765). La cause était donc le démarrage, pas la tête.
- Avec la tête figée, l'écart entre l'IPD et la distance des yeux tombe à `0.000e+00` m. Les écarts de l'ordre de 1e-07 m des autres essais viennent donc des calculs de rotation en `float32`, quand la tête bouge.
- En DirectX 11, la pire image tombe juste après la chauffe dans les trois essais : image 54 (13.622 ms), image 48 (13.564 ms), image 39 (14.106 ms). Chacune vaut environ deux périodes d'écran (2 x 6.944 = 13.888 ms) : une image qui a manqué un rafraîchissement. En Vulkan, la pire image, 24.276 ms (image 1577), vaut 3.5 périodes et tombe au milieu de l'essai.

Hypothèse réfutée : après un premier essai DirectX 11 qui démarrait en 1.957 s, j'ai supposé que c'était la compilation des nuanceurs au premier lancement, et qu'un second lancement irait plus vite grâce au cache. Le second lancement a mis 1.677 s, le troisième 1.317 s. Le démarrage lent revient à chaque fois. Je ne sais pas encore ce que fait le kit pendant ces 1.6 s.

Ce que la mesure ne dit pas : « aucune erreur dans le journal » ne prouve pas que les images sont soumises sans erreur. La couche de validation Vulkan n'apparaît pas dans la liste des couches chargées, donc une mauvaise utilisation de Vulkan ne serait pas signalée. La suite, le 27 décembre, est à la fin de ce fichier. Le journal DirectX 11 ne nomme pas la carte utilisée. Le temps de travail ne compte que le processeur : il ne compare pas le coût des deux backends sur la carte graphique. Avec la synchronisation verticale, les deux backends donnent la période de l'écran, quel que soit leur coût. Règle générale : pour comparer deux backends, il faut mesurer le temps de la carte graphique, pas le temps d'image.
## S4 - Cout de la stereo, et une optimisation (24P817)

Machine : Lenovo 20M6S3Q000, i7-8550U, 16 Go, UHD 620, ecran 60 Hz (meme machine qu'en S1).
Build : `jenga build --target VR42 --config Release`, Windows x86_64, llvm-mingw.
Pourquoi le "temps de dessin seul" : le temps d'image est cale sur l'ecran (mediane 16,652 ms
sur 3000 images, comme les 16,567 ms de S1) et cache tout. J'ai donc ajoute dans src/main.cpp
une serie "temps de dessin seul" (le dessin des yeux, sans l'attente de l'ecran ; le chrono s'arrete avant Present).

Chaque lancement : 3000 images, les 30 premieres ecartees (2970 gardees), fenetre laissee
tranquille, sortie console enregistree (NK_LOG_CONSOLE=1).
Commandes (dossier Build\Bin\Release-Windows\VR42) :
- 2 yeux, version optimisee : `.\VR42.exe --images 3000`
- 1 oeil : `.\VR42.exe --images 3000 --un-oeil`
- 2 yeux, ancienne version : `.\VR42.exe --images 3000 --sans-cache`
5 passes, dans l'ordre cache / sans-cache / un-oeil a chaque passe (pour que la derive de
la machine touche les trois de la meme facon). Resultats bruts : mesures-s4.csv.

### Les 15 mesures (dessin seul, mediane et centile 99, en ms)

| passe | 2 yeux optimise | 2 yeux avant | 1 oeil |
|-------|-----------------|--------------|--------|
| 1 | 0,049 / 0,190 | 0,087 / 0,232 | 0,033 / 0,089 |
| 2 | 0,084 / 0,157 | 0,086 / 0,175 | 0,049 / 0,105 |
| 3 | 0,077 / 0,182 | 0,057 / 0,153 | 0,056 / 0,290 |
| 4 | 0,039 / 0,154 | 0,093 / 2,304 | 0,187 / 2,232 |
| 5 | 0,083 / 0,390 | 0,057 / 0,355 | 0,270 / 4,868 |
| mediane des 5 medianes | 0,077 | 0,086 | 0,056 |

Les passes 4 et 5 du "1 oeil" sont perturbees (centile 99 de 2 a 5 ms : un autre processus
de Windows a pris du temps). Je les garde dans le tableau, mais je ne m'appuie pas dessus.
Avant ces 15 mesures, j'avais fait 5 lancements d'essai (2 yeux optimise 0,076 et 0,054 ;
2 yeux avant 0,050 et 0,070 ; 1 oeil 0,043) : ils vont dans le meme sens de dispersion.

### 1. Cout de la stereo
Mediane du dessin seul : 0,056 ms avec un oeil, 0,077 ms avec deux (rapport 1,4 ; en ne
gardant que les passes 1 a 3, non perturbees, 0,049 contre 0,077, rapport 1,6).
Deux yeux ne coutent donc pas deux fois un oeil : une partie du travail par image ne depend
pas du nombre d'yeux (ouverture du rendu 2D, appels d'image). C'est mon interpretation, je
ne l'ai pas isolee par une mesure. En valeur absolue, le deuxieme oeil ajoute de l'ordre de
0,02 ms, soit environ 0,1 % des 16,7 ms d'une image : sur cette scene (grille, cube, un panneau
de deux lignes), la stereo ne coute presque rien. Cette conclusion ne vaut que pour cette scene.

### 2. Optimisation : cache de LargeurLettre, PixelsParRadian sorti de la boucle
Changement : EcrireLigne (nouvelle) contre EcrireLigneAvant (ancienne, activee par
`--sans-cache`). Le texte affiche est le meme. Avant : chaque lettre appelait deux fois
LargeurLettre et recalculait PixelsParRadian (une tangente).
Resultat : mediane des medianes 0,077 ms (optimise) contre 0,086 ms (avant), soit 0,009 ms
de moins (environ 10 %). Mais les cinq medianes de chaque version vont de 0,039 a 0,084
(optimise) et de 0,057 a 0,093 (avant) : elles se chevauchent largement, et l'optimise est
meilleur dans 3 passes sur 5 seulement. Deux lancements identiques diffèrent souvent de plus
que cela (0,076 et 0,054 pour la meme version).
Conclusion honnete : je n'ai pas pu montrer de gain. Il est au mieux de l'ordre de 0,01 ms
et reste dans le bruit de ma machine. La cause probable (hypothese, non mesuree) est que le
travail de ces deux lignes est tres petit devant le reste du dessin. Pour mesurer un si petit
gain, il faudrait chronometrer EcrireLigne seule, avec bien plus d'appels.
Je garde la nouvelle version : elle donne le meme affichage, ne coute pas plus, et supprime
des calculs repetes ; mais je ne dis pas qu'elle est plus rapide de maniere prouvee.

Limite de la mesure : le "temps de dessin seul" ne compte que le processeur, parce que le chrono
s'arrete avant Present. Le cout de la stereo sur la carte graphique n'est pas mesure ici : mes
conclusions (rapport 1,4 a 1,6, 0,02 ms de plus) portent sur le temps du processeur seulement.

## S4 : la lumière peinte, et le coût du deuxième œil sur la carte graphique, Yohan Mbe

Peindre la lumière sur les faces fait passer l'image de 36.201 ms à 6.930 ms, soit au moins 5.2 fois moins.

Machine : Acer Nitro AN515-57, carte intégrée Intel UHD Graphics, écran à 144 Hz, Vulkan, version Release. 26 décembre 2026, vers 20 h 26. Tête figée à l'entrée (`NK_XR_SIM_POSE="0,0,0,1.7,0"`), salle de 45 éléments, 400 images par lancement, les 30 premières écartées. 3 passes, en alternant les deux versions. Les lancements avec un œil ont été faits juste après.

- lumière peinte : `VR42.exe --images 400`
- lumière calculée à chaque pixel : `VR42.exe --images 400 --pbr`
- la même, un seul œil : `VR42.exe --images 400 --pbr --un-oeil`

Temps d'image, médiane / centile 99, en ms :

| passe | lumière peinte, 2 yeux | par pixel, 2 yeux | par pixel, 1 œil |
|---|---|---|---|
| 1 | 6.942 / 8.219 | 35.980 / 43.332 | 18.754 / 22.745 |
| 2 | 6.930 / 7.759 | 36.201 / 41.268 | 18.682 / 20.333 |
| 3 | 6.928 / 7.795 | 36.342 / 44.712 | 18.671 / 20.621 |
| médiane des 3 | 6.930 | 36.201 | 18.682 |

### Ce que j'ai changé

Le matériau par défaut du kit calcule la lumière à chaque pixel. Dans la salle, tous les pavés sont alignés sur les axes, donc une face tournée vers le haut reçoit la même lumière partout. Je l'ai peinte une fois dans la couleur des 6 faces du cube, et le matériau Unlit du kit affiche cette couleur sans rien calculer.

J'avais d'abord accusé les ombres, l'occlusion ambiante et le halo. Je les ai coupés et l'image est restée à 33.8 ms : ce n'était pas eux. Avec 4 fois moins de pixels, elle est descendue à 11.4 ms, ce qui désigne le calcul par pixel. Ces deux essais n'ont été lancés qu'une fois.

### Le deuxième œil

36.201 / 18.682 = 1.938. Quand la carte graphique fait le gros du travail, le deuxième œil double presque le temps d'image. La mesure précédente donne 1.4, parce qu'elle chronomètre le processeur seul, avant l'affichage.

### Là où ces chiffres trompent

6.930 ms est la durée d'une image de l'écran (1000 / 144 = 6.944). Le programme attend l'écran, donc le vrai temps de dessin est plus court et je ne le connais pas. Le gain de 5.2 est un minimum. Pour la même raison, comparer un œil et deux avec la lumière peinte donnerait deux fois 6.9 ms, et ferait croire que le deuxième œil est gratuit.

La lumière peinte a un prix : pas d'ombre portée, et un meuble tourné de 45 degrés a une lumière fausse. C'est le cas des 3 planches inclinées de l'arche PlayStation, ajoutées après cette mesure.

## S4 : les deux backends avec la validation (22P005)

Le programme n'est sans erreur de validation sur aucun des deux backends. Les mêmes messages sortent d'un exemple du kit, sans mon code.

| Backend | Erreurs par image, 2 yeux | Où, dans le kit | Certitude |
|---|---|---|---|
| Vulkan | 10, dont 4 sur la profondeur | `NkVulkanDevice.cpp`, ligne 2276 | lu dans le code, d'accord avec le message |
| Vulkan | les 6 autres | `NkRendererImpl.cpp`, ligne 1839, pour 2 d'entre elles (image en RGBA) ; ligne non trouvée pour 4 | en partie |
| DirectX 11 | 12 | `NkDirectX11CommandBuffer.cpp`, lignes 273 et 274 | cause probable |

À l'oeil, je ne vois pas de défaut à l'écran. Cela ne prouve pas que l'image est juste : la couche dit que des appels sont faux.

### DirectX 11

La couche de validation signale 12 erreurs par image. Sans elle, le journal en écrivait 0.

Machine : Acer Nitro AN515-57, carte Intel UHD, 27 décembre 2026, build Release. La couche de validation vérifie chaque appel graphique et écrit les fautes au journal. L'option `--validation` la demande.

| Essai en DirectX 11 | Images | Lignes `[ERR]` | Par image |
|---|---|---|---|
| 2 yeux | 400 | 4800 | 12 |
| 2 yeux | 100 | 1200 | 12 |
| 1 oeil (`--un-oeil`) | 100 | 600 | 6 |
| 2 yeux, sans le post-traitement (essai provisoire) | 100 | 400 | 4 |

Il n'y a que 2 messages différents, 2400 fois chacun sur 400 images. En voici un, tel quel :

```
[NkRHI_DX11][9/343] ID3D11DeviceContext::Draw: Input Assembler - Vertex Shader linkage error: Signatures between stages are incompatible. Semantic 'SV_VertexID' is defined for mismatched hardware registers between the output stage and input stage.
```

Une cause possible se lit dans le kit, fichier `NkDirectX11CommandBuffer.cpp`, lignes 273 et 274 : `if (pipe->il) mDeferred->IASetInputLayout(pipe->il);`. La description des sommets n'est changée que si le nouveau dessin en a une. Un dessin plein écran, comme le lissage des bords, n'en a pas : il garde celle des meubles. L'essai sans post-traitement va dans ce sens, puisque 800 erreurs sur 1200 disparaissent. Il en reste 4 par image, et je n'ai pas trouvé quel dessin les donne. Je n'ai pas modifié le kit.

### Vulkan

La couche manquait sur ma machine : le journal écrivait `Validation layer demandee mais absente -> ignoree`, et 0 erreur. Je l'ai installée le 27 décembre au soir (SDK Vulkan 1.4.370.0 de LunarG). Elle trouve 16 erreurs par image. J'en ai corrigé 6, il en reste 10.

Même machine, tête figée à l'entrée, 2 yeux. Par défaut, la couche se tait après 10 fois le même message : j'ai levé cette limite, sinon elle n'écrit que 45 erreurs sur 100 images comme sur 400.

| Essai en Vulkan | Images | Lignes `[ERR]` | Par image, sans les 5 fixes |
|---|---|---|---|
| avant la correction (8b9900a) | 100 | 1605 | 16 |
| avant la correction (8b9900a) | 200 | 3205 | 16 |
| après la correction (d9a3b34) | 100 | 1005 | 10 |
| après la correction (d9a3b34) | 200 | 2005 | 10 |

Journaux : `app_2026-12-27_224431_17100.log`, `224435_14060`, `224559_3780` et `224604_20460`.

Les 6 corrigées venaient de moi. L'image de chaque oeil était en RGBA, alors que le kit prépare ses dessins pour le format de la fenêtre, ici BGRA. Je l'ai passée en BGRA. La capture d'écran est la même au pixel près avant et après, en Vulkan et en DirectX 11. En DirectX 11, le nombre d'erreurs ne change pas : 1200 sur 100 images, 2400 sur 200.

Les 10 qui restent, par image, viennent de dessins que le kit prépare lui-même :

- 4 : le dessin est préparé avec une profondeur, la passe n'en a pas ;
- 2 : le dessin est préparé pour BGRA, la passe écrit en RGBA. Le programme ne choisit pas ce format : c'est une image intermédiaire du kit ;
- 4 : une passe relit la profondeur déjà dessinée, mais la déclare vide au départ. Cela se lit dans `NkVulkanDevice.cpp`, ligne 2276 : `ad.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;`, même quand il faut la garder. Sur ma carte Intel, je ne vois pas de défaut. Sur une autre carte, la profondeur pourrait être perdue.

Les 5 fixes, une seule fois par lancement : 2 à la création des passes (la même ligne 2276), 2 à la première image, 1 à la fermeture, pour 68 objets non libérés. Je n'ai pas cherché qui devait libérer ces objets. Je n'ai pas modifié le kit.

### L'exemple du kit, sans mon code

`MonProjetR3D` est un exemple livré avec le kit : un sol, un cube, une sphère, une seule scène par image. Je l'ai copié à part et construit avec le même compilateur. Même machine, 28 décembre 2026, à partir de 10 h 19.

Essai A, l'exemple tel quel. Seul ajout dans son code, l'activation de la validation :

```
devInit.context.vulkan.validationLayers = devInit.context.vulkan.debugMessenger = true;
devInit.context.dx11.debugDevice = true;
```

Essai B, le même avec les réglages de mon programme : 3D, post-traitement et image hors écran seulement, sans ombres, sans SSAO, sans bloom, sans tone mapping, gamma 1, image en BGRA.

| Essai | Backend | Images | Lignes `[ERR]` | Par image |
|---|---|---|---|---|
| A | Vulkan | 100 | 1317 | 13, plus 17 fixes |
| A | Vulkan | 200 | 2617 | 13, plus 17 fixes |
| A | DirectX 11 | 100 | 4000 | 40 |
| A | DirectX 11 | 200 | 8000 | 40 |
| B | Vulkan | 100 | 503 | 5, plus 3 fixes |
| B | Vulkan | 200 | 1003 | 5, plus 3 fixes |
| B | DirectX 11 | 50 | 700 | 14 |
| B | DirectX 11 | 100 | 1400 | 14 |

Comparaison par image, message par message. Mon programme dessine 2 scènes, une par oeil :

| Message | Essai B, 1 scène | Mon programme, 2 yeux |
|---|---|---|
| Vulkan, profondeur prévue, absente de la passe | 2 | 4 |
| Vulkan, dessin prévu pour BGRA, passe en RGBA | 1 | 2 |
| Vulkan, profondeur déclarée vide puis relue (`READ_AFTER_WRITE`) | 1 | 2 |
| Vulkan, profondeur déclarée vide puis relue (`WRITE_AFTER_WRITE`) | 1 | 2 |
| DirectX 11, `Vertex Shader linkage error` | 6 | 12 |

Le compte est le double, pour 2 fois plus de scènes, et les messages sont les mêmes. Les 8 autres erreurs de l'essai B en DirectX 11 parlent d'une texture en cube. Mon programme ne les donne pas : l'exemple utilise le matériau éclairé du kit, le mien un matériau sans lumière.

L'exemple crée aussi son image en RGBA, avec les mêmes erreurs de format que mon programme avant la correction.

Ce que cet essai ne prouve pas : à la fermeture, l'exemple laisse 20 objets non libérés, mon programme 68. Je ne sais pas si la différence vient seulement du deuxième oeil. Et 4 erreurs Vulkan par image restent sans ligne précise.

Règle générale : zéro erreur ne veut rien dire tant qu'on n'a pas vérifié que quelqu'un cherche les erreurs.

## S5 : la salle complète sur les deux backends, Yohan Mbe

La salle complète tient la cadence de mon écran : 6.934 ms de médiane en Vulkan, 6.945 ms en DirectX 11, sans image lente sur 2970.

Machine : Acer Nitro AN515-57, carte Intel UHD Graphics, écran à 144 Hz, sur secteur. Programme du commit 4807cc0, Release. 29 décembre 2026, 22 h 41, journaux `app_2026-12-29_224134_26976.log` (Vulkan) et `app_2026-12-29_224157_24776.log` (DirectX 11).

Méthode : 121 éléments, soit les 117 de la salle et les 4 clients assis. Tête figée à l'entrée (`NK_XR_SIM_POSE="0,0,0,1.7,0"`), un lancement par backend, sans la validation :

```
.\Build\Bin\Release-Windows\VR42\VR42.exe --joueurs --images 3000
```

Extrait du journal Vulkan :

```
[VR42] salle : 121 elements charges
[VR42] ecart max entre IPD demande et distance des yeux : 2.757e-07 m
[VR42] temps d'image sur 2970 images (les 30 premieres ecartees) :
[VR42]   moyenne 6.946 ms, mediane 6.934 ms, centile 99 7.875 ms, pire 9.796 ms (image 123)
[VR42]   0 images lentes (plus de 2 fois la mediane)
[VR42] temps de travail (sans l'attente de l'ecran) sur 2970 images (les 30 premieres ecartees) :
[VR42]   moyenne 1.283 ms, mediane 1.227 ms, centile 99 2.159 ms, pire 2.599 ms (image 42)
[VR42]   5 images lentes (plus de 2 fois la mediane)
```

Extrait du journal DirectX 11 :

```
[VR42] salle : 121 elements charges
[VR42] ecart max entre IPD demande et distance des yeux : 2.757e-07 m
[VR42] temps d'image sur 2970 images (les 30 premieres ecartees) :
[VR42]   moyenne 6.944 ms, mediane 6.945 ms, centile 99 7.182 ms, pire 7.386 ms (image 689)
[VR42]   0 images lentes (plus de 2 fois la mediane)
[VR42] temps de travail (sans l'attente de l'ecran) sur 2970 images (les 30 premieres ecartees) :
[VR42]   moyenne 1.634 ms, mediane 1.587 ms, centile 99 2.139 ms, pire 3.053 ms (image 2609)
[VR42]   0 images lentes (plus de 2 fois la mediane)
```

La tête était figée, et pourtant la distance des yeux s'écarte de l'IPD de 2.757e-07 m. Le 13 décembre, cet écart était nul. La tête est maintenant à 4.27 m de l'origine : un `float32` y avance par pas de 4.77e-07 m, donc deux positions proches ne se soustraient plus sans arrondi.

Ce que la mesure ne dit pas : le temps de travail est celui du processeur. Celui de la carte graphique est caché par l'attente de l'écran, je sais seulement qu'il tient dans 6.944 ms. L'erreur de prédiction vaut 0 dans ces journaux parce que la tête ne bouge pas : cet essai ne dit rien de la prédiction.

## S5 : la salle complète sur ma machine (24P817)

La salle complète ne tient pas la cadence de mon écran : 23.279 ms de médiane pour un écran à 60 Hz, qui affiche une image toutes les 1000 / 60 = 16.667 ms. Le processeur, lui, travaille 6.932 ms par image : ce n'est pas lui qui retient l'image. Le temps de la carte graphique n'est pas mesuré, je ne peux donc pas dire ce qu'elle prend.

Machine : Lenovo 20M6S3Q000, i7-8550U, 16 Go, Intel UHD Graphics 620, écran 60 Hz (même machine qu'en S1), secteur. Programme du commit 745b65a, Release. 121 éléments, soit les 117 de la salle et les 4 clients assis.

Méthode : tête figée à l'entrée (`NK_XR_SIM_POSE="0,0,0,1.7,0"`), sans la validation, comme pour la mesure de Yohan Mbe :

```
.\Build\Bin\Release-Windows\VR42\VR42.exe --joueurs --images 3000
```

Série 1, le 02/01/2027 à 10 h 01, journal `app_2027-01-02_100113_1264.log`, 2837 images mesurées :

```
[VR42] salle : 121 elements charges
[VR42] temps d'image sur 2837 images (les 30 premieres ecartees) :
[VR42]   moyenne 24.706 ms, mediane 23.279 ms, centile 99 45.029 ms, pire 1601.874 ms (image 2433)
[VR42]   27 images lentes (plus de 2 fois la mediane)
[VR42] temps de travail (sans l'attente de l'ecran) sur 2837 images (les 30 premieres ecartees) :
[VR42]   moyenne 6.720 ms, mediane 6.932 ms, centile 99 12.088 ms, pire 66.017 ms (image 83)
[VR42]   8 images lentes (plus de 2 fois la mediane)
[VR42] temps de dessin seul sur 2837 images (les 30 premieres ecartees) :
[VR42]   moyenne 6.489 ms, mediane 6.685 ms, centile 99 11.706 ms, pire 65.882 ms (image 83)
[VR42]   8 images lentes (plus de 2 fois la mediane)
```

Série 2, le même jour à 10 h 05, journal `app_2027-01-02_100502_6760.log`. Elle s'est arrêtée à 895 images mesurées, avant les 3000 demandées, et je ne sais pas pourquoi :

```
[VR42] salle : 121 elements charges
[VR42] temps d'image sur 895 images (les 30 premieres ecartees) :
[VR42]   moyenne 22.073 ms, mediane 21.788 ms, centile 99 34.149 ms, pire 60.008 ms (image 816)
[VR42]   2 images lentes (plus de 2 fois la mediane)
[VR42] temps de travail (sans l'attente de l'ecran) sur 895 images (les 30 premieres ecartees) :
[VR42]   moyenne 7.334 ms, mediane 7.214 ms, centile 99 11.642 ms, pire 13.250 ms (image 912)
[VR42]   0 images lentes (plus de 2 fois la mediane)
```

Ce que la mesure dit. Médiane de 23.279 ms dans la série 1 et de 21.788 ms dans la série 2, soit 1.4 fois et 1.3 fois la durée d'une image à 60 Hz (16.667 ms). Le 13 décembre, avant que la salle soit dessinée, la médiane était de 16.567 ms sur cette machine. Chez Yohan Mbe, avec la même salle, sur son écran à 144 Hz : 6.934 ms (mesure du 29 décembre, plus haut).

Ce que la mesure ne dit pas. La série 1 a une image à 1601.874 ms (image 2433), la série 2 n'a pas d'image au-delà de 60.008 ms, mais elle est plus courte : je ne sais pas d'où vient cette image, et une seule série longue ne permet pas de dire si elle revient. La prédiction n'est pas mesurée ici : la tête est figée, son erreur vaut 0.
