# Mesures

Chaque chiffre avec sa machine, sa méthode et sa date.

## Temps d'image, Yohan Mbe

Médiane 6.941 ms sur 9878 images. C'est la période de l'écran à 144 Hz (1000 / 144 = 6.944 ms) : la synchronisation verticale cadence la boucle, et ce chiffre ne dit pas encore ce que coûte le rendu.

Machine : Acer Nitro AN515-57, Intel Core i7-11800H à 2.30 GHz, 16 Go de mémoire à 3200 MT/s, Intel UHD Graphics (128 Mo, carte intégrée), écran à 144 Hz, Windows 11.

Programme : VR42 du commit 21e6273, construit en Release par llvm-mingw 18.1.8 avec le kit R3D 1.1.0. API Vulkan, choisie seule par le moteur. Simulateur NKXR, IPD 0.063 m.

Méthode : un `NkChrono` (NKTime) remis à zéro à la fin de chaque tour de boucle donne la durée de chaque image. Les 30 premières images sont écartées, elles compilent les nuanceurs. Médiane : élément (n-1)/2 de la liste triée. Centile 99 : élément (n-1)*99/100. Pendant environ 1 minute, Yohan a tourné la tête à la souris et marché au clavier, puis fermé la fenêtre.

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
- La distance entre les deux yeux reste égale à l'IPD à 5.960e-07 m près. C'est l'arrondi des `float32` : loin de l'origine de la scène, le pas représentable grandit avec la position, et Yohan a marché.

Ce que la mesure ne dit pas : avec la synchronisation verticale, une image qui coûte 1 ms et une image qui coûte 6 ms durent toutes deux 6.944 ms. Pour comparer au budget du cours (à 72 Hz, 13.9 - 8 = 5.9 ms pour le code), il faut mesurer le temps de travail de l'image, sans l'attente de l'écran. Règle générale : un temps d'image égal à la période de l'écran mesure l'écran, pas le programme.

Le moteur n'a vu qu'une carte, l'Intel UHD Graphics. La carte dédiée de la machine, une NVIDIA GeForce RTX 3070 Laptop GPU, est présente sur le bus PCI avec son pilote 32.0.16.1074, mais Windows l'a arrêtée (code 43, `CM_PROB_FAILED_POST_START`, relevé le 13 décembre 2026 par `Get-PnpDevice`). Toutes les mesures de ce fichier sont faites sur la carte intégrée.
