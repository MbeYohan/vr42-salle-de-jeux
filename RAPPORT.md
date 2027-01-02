# Rapport, VR-42

La game zone de l'hôtel United, à Mbankomo, est rebâtie à l'échelle 1 et se parcourt dans le simulateur à 144 images par seconde. On peut y faire 3 des 7 étapes de l'ouverture décrites par Ernest, le responsable : allumer les télés, allumer les climatiseurs, sortir les 4 manettes et les poser à leur place. Deux exigences ne sont pas tenues : la couche de validation signale encore des erreurs à chaque image, et une partie des positions est estimée à 10 cm près au lieu de 2.

État au 29 décembre 2026. Équipe : Yohan Mbe (22P005) et Kenne Takoudjou Franck Manuel (24P817).

## Où nous en sommes

| Exigence | État | Ce qui le montre |
|---|---|---|
| Pièce aux cotes, mètre virtuel | en partie | 23 cotes prises au ruban. 6 sont comparées à la scène au démarrage, écart maximal 9.537e-07 m. Des positions restent estimées sur photo |
| Deux yeux, écart réglable | fait | `--ipd`. Distance des yeux égale à l'IPD demandé à 2.757e-07 m près |
| Temps d'image, prédiction active puis inactive | fait | 6.934 ms de médiane. La prédiction retire 60.3 % de l'erreur d'orientation |
| 5 objets chargés, saisis, posés | fait | 6 objets : 4 manettes et 2 télécommandes, lus dans `data/salle.txt` |
| Déplacement | fait, 2 modes | 90 576 déplacements essayés, 0 à travers un obstacle |
| Panneau lisible, son placé | fait | un panneau de consignes, le temps payé au-dessus de 4 postes, un bip placé à la fin du temps |
| Pièce qui se garde | fait | F5 et F9, écart de 0.000e+00 m après rechargement |
| Image soumise sans erreur | non | 10 erreurs par image en Vulkan, 12 en DirectX 11 |
| Même application sur deux backends | fait | une variable à changer, sans recompiler |
| Étude à deux déplacements | prête | protocole et programme finis, aucune personne n'est encore passée |
| Essai d'Ernest, paquet Windows, vidéo | à faire | semaine du 4 au 10 janvier |

## La pièce

La salle tient dans un fichier texte de 117 éléments, `data/salle.txt` : un type, un nom, un centre et une taille en mètres. Corriger une cote change un nombre, sans recompiler.

![À gauche deux photos de la salle, à droite la scène vue du même endroit](docs/images/photo-et-scene.jpg)

Les cotes ne se vérifient pas une par une. Le hall mesuré d'un côté donnait 330 + 195 + 203 + 110 + 60 = 898 cm, et de l'autre 277 + 303 + 92 + 160 + 138 + 59 = 1029 cm. Les photos ont montré que le muret de 92 était compté deux fois : 1029 - 92 = 937. Il restait 937 - 898 = 39 cm, l'épaisseur du mur de l'arche. Une chaîne de cotes ne prouve rien seule, il en faut une deuxième prise sur le mur d'en face.

La salle a aussi failli être construite en miroir. Notre premier repère était gauche, alors que NKXR attend un repère droit. Le mètre virtuel n'aurait rien vu, puisqu'une pièce et son reflet ont les mêmes distances. Il a fallu vérifier un côté : en entrant, la fenêtre est à droite.

Le détail des cotes, des positions et de leur origine est dans [docs/PIECE.md](docs/PIECE.md).

## Les yeux et la cadence

| Mesure | Machine | Médiane | Centile 99 | Date |
|---|---|---|---|---|
| Temps d'image, salle complète, Vulkan | Acer Nitro, Intel UHD, 144 Hz | 6.934 ms | 7.875 ms | 29 décembre |
| Temps d'image, salle complète, DirectX 11 | la même | 6.945 ms | 7.182 ms | 29 décembre |
| Temps de travail du processeur, Vulkan | la même | 1.227 ms | 2.159 ms | 29 décembre |
| Temps de travail du processeur, DirectX 11 | la même | 1.587 ms | 2.139 ms | 29 décembre |
| Temps d'image, avant que la salle soit dessinée, Vulkan | Lenovo, Intel UHD 620, 60 Hz | 16.567 ms | 28.381 ms | 13 décembre |

1000 / 144 = 6.944 ms : ces temps d'image sont ceux de l'écran, pas ceux du programme. Le temps de travail retire cette attente. À 72 Hz, le cours laisse 13.9 - 8 = 5.9 ms au code, et le nôtre en prend 1.227. Le coût exact sur la carte graphique nous échappe, nous savons seulement qu'il tient dans une image.

Prédiction. À chaque image, le programme demande la pose de maintenant et la pose prédite pour l'instant d'affichage, puis il les compare à l'orientation mesurée quand cet instant est passé. Sur 6052 images, l'erreur moyenne est de 1.603e-01 degré avec et de 4.042e-01 sans : 1.603e-01 / 4.042e-01 = 0.397, donc 60.3 % d'erreur en moins. Avec 20 ms de latence ajoutée, le gain tombe à 30.7 %. Ces mesures datent du 13 décembre, avant que la salle soit dessinée.

Coût du deuxième oeil. Il dépend de ce qui travaille. Quand la carte graphique fait le gros de l'image, deux yeux coûtent 36.201 / 18.682 = 1.938 fois un oeil. Du côté du processeur, sur le Lenovo, 0.077 / 0.056 = 1.4 : une partie du travail ne se fait qu'une fois.

Ce qui a rendu la salle fluide. Le premier rendu plein prenait 36.201 ms par image. Nous avons accusé les ombres, à tort : sans elles, l'image restait à 33.8 ms. C'était la lumière calculée à chaque pixel. Tous les pavés sont alignés sur les axes, donc une face tournée vers le haut reçoit la même lumière partout, et nous l'avons peinte une fois pour toutes dans la couleur des faces : 6.930 ms, soit au moins 5.2 fois moins. Au moins, parce que 6.930 ms est de nouveau la durée d'une image de l'écran. Une autre optimisation, garder en mémoire la largeur des lettres, n'a pas montré de gain : 0.077 ms contre 0.086, avec des séries qui se chevauchent.

## Les deux backends et leurs erreurs

`NK_GFX_BACKEND` fait passer le programme de Vulkan à DirectX 11. Nous ne voyons pas de différence à l'écran, et le temps d'image est le même. Mais la couche de validation trouve des appels faux sur les deux.

| Backend | Notre programme, 2 yeux | Exemple du kit, mêmes réglages, 1 scène |
|---|---|---|
| Vulkan | 10 erreurs par image | 5 |
| DirectX 11, message commun | 12 | 6 |

Il y en avait 16 en Vulkan. 6 venaient de nous : l'image de chaque oeil était en RGBA, alors que le kit prépare ses dessins pour le BGRA de la fenêtre. Les 10 autres sortent aussi de `MonProjetR3D`, un exemple livré avec le kit, sans notre code. 4 d'entre elles se lisent dans `NkVulkanDevice.cpp`, ligne 2276, où la profondeur est déclarée vide même quand il faut la garder. 2 viennent d'une image intermédiaire en RGBA, `NkRendererImpl.cpp`, ligne 1839. Les 4 dernières restent sans ligne précise. Pour les 12 de DirectX 11, la cause probable est dans `NkDirectX11CommandBuffer.cpp`, lignes 273 et 274. Le relevé complet est dans [MESURES.md](MESURES.md), et nous l'avons transmis au formateur.

## Agir dans la salle

Se déplacer. Chaque mur, meuble et client assis devient un rectangle au sol, et le joueur un cercle de 20 cm de rayon. Une seule fonction, `PositionLibre`, dit si une place est permise, pour la marche comme pour le saut. Tester l'arrivée ne suffit pas : un mur n'a pas d'épaisseur, et une image lente peut faire passer de l'autre côté. Le pas est donc coupé en morceaux de 5 cm. Sans cette découpe, 5 015 des 90 576 déplacements essayés finiraient là où l'on ne peut pas aller. Le saut a le même piège en plus grand : sur une grille de 16 761 points, `PositionLibre` seule en aurait permis 10 036 à travers un mur ou un meuble. Un saut est donc aussi refusé quand un obstacle coupe la ligne entre la tête et le point.

![À gauche, le tiroir et la manette visée en jaune. Au milieu, la télé visée et les deux places vides en bleu. À droite, la télécommande des climatiseurs revient sur son support](docs/images/saisie-manettes.png)

Prendre et poser. Un rayon part de la main, un clic prend, un clic pose. Une manette est bien posée à moins de 5 cm de sa place. Les télécommandes ont demandé une autre règle. Avec le rayon de la main, à 31 cm du regard, un climatiseur regardé en face n'était jamais atteint, 0 fois sur 440 regards calculés depuis toute la salle. L'angle part maintenant de la tête, avec 15 degrés de tolérance : 440 sur 440.

Lire et entendre. La règle du cours, une lettre d'un degré, ne donne que 10 pixels dans notre simulateur, qui en a 9.87 par degré. Nous partons des pixels voulus : 1.5 x 24 / 565.5 = 0.0637 m, soit des lettres de 6.4 cm à 1.5 m. Au-dessus de chaque poste, un panneau donne le temps payé, 15 min pour une PlayStation et 10 pour un simulateur, comme dans la vraie salle. À la fin, le poste sonne depuis sa place.

Garder la salle. L'arrangement s'écrit dans un fichier JSON avec une empreinte, un nombre calculé sur toute la salle. Un fichier abîmé reste souvent lisible : sur 595 fichiers où un seul caractère change, 100 auraient donné une mauvaise salle sans rien dire. Avec l'empreinte, aucun n'est accepté.

## L'étude

Elle compare la marche et le saut sur la même tâche : prendre les 4 manettes dans le tiroir et les poser sous les télés 1 et 2, avec 4 clients assis comme obstacles. 6 personnes passeront, 3 commenceront par la marche et 3 par le saut. Le protocole a été commité dès la semaine 2 et précisé jusqu'au 29 décembre, avant toute passation. Un script lit la consigne dans le protocole, lance les étapes dans l'ordre et prévient si le programme change entre deux personnes. Le programme écrit le temps, les collisions, les manettes mal posées et le chemin. L'analyse sera dans docs/ETUDE.md.

## Quand nos chiffres mentaient

| Ce que nous lisions | Pourquoi c'était faux | Ce que nous faisons maintenant |
|---|---|---|
| Notre premier temps de travail | il comptait l'attente de l'écran, cachée dans `BeginFrame` | retirer cette attente, et comparer tout temps d'image à 1000 / 144 |
| Une prédiction pire que rien, 5.988e-01 degré contre 4.167e-01 | jugée une image trop tôt : elle vise 13.888 ms plus loin, l'écran affiche toutes les 6.944 ms | juger une prédiction à l'instant qu'elle vise |
| 0 erreur au journal, sur les deux backends | la couche de validation n'était pas active | vérifier que quelqu'un cherche les erreurs avant de croire à zéro |
| 6 cotes justes à 1e-06 m près | le mètre virtuel compare la scène au relevé, pas à la vraie salle | comparer aussi la scène aux photos, prises du même endroit |
| 2 collisions en glissant le long d'une seule porte | un pas passe parfois entre deux refus | un contact finit après 0.3 s sans refus |

## Ce qui ne marche pas

- Les positions estimées sur photo sont justes à 10 cm près environ. L'arrière du comptoir, là où est le tiroir, est le premier à reprendre au ruban. Nous n'avons pas mesuré les diagonales : rien ne prouve que les murs sont d'équerre.
- 4 étapes de l'ouverture manquent : le courant, les rideaux, la charge des casques, l'ordinateur du simulateur de conduite. Les PS5 ne s'allument pas non plus après la pose des manettes.
- Le sujet parle de 4 postes à préparer. Dans la vraie salle, 2 seulement reçoivent des manettes à l'ouverture. Nous avons gardé la vraie salle.
- La hauteur ne compte pas dans les obstacles. On passe par-dessus ce qui fait moins de 20 cm, et l'estrade de 30 cm arrête alors qu'on y monte en vrai.
- Les calculs de panneau et de son de `panneau.h` et `son.h`, avec l'atténuation derrière un mur, ont leur test mais le programme ne s'en sert pas encore. Un bip s'entend donc à travers les murs.
- Les meubles sont des pavés sans texture ni ombre portée, et un meuble incliné a une lumière fausse.
- En DirectX 11, la fenêtre reste noire 1.3 à 1.7 s au démarrage. Nous ne savons pas ce que le kit fait pendant ce temps.
- Rien n'a été essayé avec un vrai casque. La visée des télécommandes suit la tête, il faudra la revoir ce jour-là.
- La salle complète n'est mesurée que sur une machine, et sur sa carte intégrée : sa RTX 3070 est arrêtée par Windows (code 43).

## La part de chaque membre

| Membre | Ce qu'il a fait | Où |
|---|---|---|
| Yohan Mbe (22P005) | relevé de la salle, plan et positions ; lecture et dessin de la salle, mètre virtuel, sauvegarde | docs/PIECE.md, src/piece |
| Yohan Mbe | boucle du simulateur, deux yeux, temps d'image, prédiction, deux backends et relevé des erreurs de validation | src/main.cpp, MESURES.md |
| Yohan Mbe | marche et obstacles, prise et pose des objets, télécommandes | src/interaction : deplacement, saisie |
| Yohan Mbe | temps payé et bips, mode étude et script de passation | src/interface/temps, src/etude, etude |
| Kenne Takoudjou Franck Manuel (24P817) | saut visé au sol, règle du point caché avec sa marge de 1 cm, chemin enregistré et dessiné, et leur test sur la vraie salle | src/interaction : saut, chemin, tests/saut_test.cpp |
| Kenne Takoudjou Franck Manuel | calculs du panneau lisible et du son placé, avec leur test, pas encore branchés dans le programme | src/interface : panneau.h, son.h |
| Kenne Takoudjou Franck Manuel | temps d'image sur sa machine, coût de la stéréo, optimisation des lettres, option `--un-oeil` | MESURES.md, src/main.cpp |

`src/interaction` est sous la responsabilité de Kenne Takoudjou Franck Manuel, mais nous l'avons fait à deux : la marche et la prise des objets ont été écrites par Yohan Mbe. Yohan Mbe a écrit le protocole de l'étude, avec les règles du saut de Kenne Takoudjou Franck Manuel. L'aide reçue pour le code et les textes est déclarée ligne par ligne dans [CREDITS.md](CREDITS.md).

La première semaine, notre dépôt ne contenait que des gabarits vides et le jalon a été raté. La salle n'a pu être mesurée que le 22 décembre, donc la pièce aux cotes, les objets et la marche sont arrivés en semaine 4 au lieu des semaines 1 et 2.
