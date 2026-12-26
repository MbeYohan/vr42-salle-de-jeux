# La pièce : game zone de l'hôtel United, Mbankomo

La salle fait 3 postes PlayStation, un comptoir et un espace de simulateurs. Je l'ai mesurée le 22 décembre 2026 à 14 h 12, avec un mètre ruban de 7.5 m. Les cotes sont en centimètres.

![Plan coté de la game zone](images/plan-salle.png)

## La personne servie et son usage

Ernest est responsable de la game zone. L'usage, dans ses mots : « simuler mon arrivée en salle l'installation des appareils ». Une personne qui débute doit apprendre à ouvrir la salle avant l'arrivée des clients.

Ernest estime l'ouverture à 5 min pour lui-même et à environ 15 min pour un débutant. Ce sont des estimations, personne ne les a chronométrées. Ernest est d'accord pour les mesures et les photos, et essaiera l'application à la fin du projet.

L'ouverture se fait dans cet ordre :

1. appuyer sur l'interrupteur qui donne le courant à toute la salle ;
2. monter les rideaux ;
3. allumer les télés avec la télécommande universelle (le simulateur de conduite a la sienne) ;
4. allumer les 2 climatiseurs ;
5. sortir 4 manettes PS5 du tiroir du comptoir, les poser sur les étagères sous les télés 1 et 2, allumer les 2 PS5 ;
6. vérifier les casques VR ou les mettre en charge ;
7. allumer l'ordinateur du simulateur de conduite et son écran.

Les manettes PS4 restent dans le tiroir jusqu'à ce qu'un client les demande. L'étape 5 est celle où un objet change de place : c'est elle qui demande des cotes justes.

## Les cotes mesurées au ruban

| N° | Cote | cm | Photo |
|---|---|---|---|
| 1 | Hall, mur de la fenêtre et de la climatisation | 355 | [hall](images/hall-comptoir.jpg) |
| 2 | Hall, mur derrière le comptoir, jusqu'à l'arche | 277 | [comptoir](images/comptoir.jpg) |
| 3 | Passage de l'arche entre ses deux montants | 303 | [arche](images/poste-3-et-arche.jpg) |
| 4 | Comptoir : longueur x largeur x hauteur | 180 x 84 x 124 | [comptoir](images/comptoir.jpg) |
| 5 | Comptoir : distance au mur de la fenêtre | 54 | [hall](images/hall-comptoir.jpg) |
| 6 | Tiroir des manettes : hauteur depuis le sol | 80 | [tiroir](images/tiroir-manettes.jpg) |
| 7 | Salle PlayStation, mur des télés 1 et 2 | 455 | [postes 1 et 2](images/postes-1-et-2.jpg) |
| 8 | Salle PlayStation, mur de la télé 3 | 385 | [poste 3](images/poste-3-et-arche.jpg) |
| 9 | Grande télé : largeur x hauteur | 95 x 53 | [poste 2](images/etagere-poste-2.jpg) |
| 10 | Écart entre les télés 1 et 2 | 91 | [postes 1 et 2](images/postes-1-et-2.jpg) |
| 11 | Étagère de console : largeur | 60 | [poste 2](images/etagere-poste-2.jpg) |
| 12 | Étagère : hauteur depuis le sol, puis distance à l'écran | 43, puis 57 | [poste 2](images/etagere-poste-2.jpg) |
| 13 | Fauteuil : largeur, assise, hauteur totale | 74, 48, 67 | [poste 3](images/poste-3-et-arche.jpg) |
| 14 | Deux fauteuils collés | 150 | [poste 3](images/poste-3-et-arche.jpg) |
| 15 | Premier fauteuil du poste 1 au mur de gauche | 80 | [postes 1 et 2](images/postes-1-et-2.jpg) |
| 16 | Passage entre le poste 3 et la rangée du fond | 70 | [poste 3](images/poste-3-et-arche.jpg) |
| 17 | Grande fenêtre : largeur x hauteur, à 80 du sol | 150 x 130 | [poste 3](images/poste-3-et-arche.jpg) |
| 18 | Ouvertures du mur de droite : couloir, mur, porte | 100, 35, 76 | [mur](images/mur-aux-deux-passages.jpg) |
| 19 | Porte principale : largeur x hauteur | 195 x 215 | [hall](images/hall-comptoir.jpg) |
| 20 | Estrade des simulateurs : hauteur | 30 | [simulateurs](images/simulateurs.jpg) |

Les murs sont ramenés à une seule hauteur, 250. C'est un choix : je ne reproduis pas les différences de plafond.

## Les positions

L'origine est le coin au sol entre le mur de la fenêtre et le mur du comptoir. x suit le mur du comptoir vers l'arche. z va vers la porte d'entrée, donc la salle PlayStation est en z négatif.

| Élément | x | z | D'où vient la position |
|---|---|---|---|
| Comptoir | 54 à 234 | 50 à 134 | x mesuré, z estimé sur photo |
| Salle PlayStation | 217 à 672 | -385 à 0 | déduite : 277 - 60 = 217, puis 217 + 455 = 672 |
| Fauteuils du poste 1 | 297 à 447 | -295 à -245 | x mesuré, z estimé |
| Fauteuils du poste 2 | 452 à 602 | -295 à -245 | x mesuré, z estimé |
| Fauteuils du poste 3 | 297 à 347 | -175 à -25 | estimée, passage de 70 mesuré |
| Télé 1 | 302 à 397 | -385 | estimée, écart de 91 mesuré |
| Télé 2 | 488 à 583 | -385 | estimée, écart de 91 mesuré |
| Télé 3 | 217 | -115 à -20 | estimée |

Une position estimée vient d'un calcul sur les photos, avec une télé de 95 et le comptoir de 180 comme règles. Elle est juste à 10 cm près environ. La scène doit l'être à 2 cm : ces positions restent à reprendre au ruban, et le fichier de la salle change sans que le programme change.

La manette PS5 n'a pas été mesurée. Ses dimensions sont celles d'une fiche publiée : environ 16.0 x 6.6 x 10.6 (largeur, hauteur, profondeur), sans la plus grande saillie. Source : [PSU, DualSense specifications](https://psu.com/news/dualsense-wireless-controller-specifications-guide).

## Là où le relevé mentait

**L'arche.** Côté salle PlayStation, 60 de mur et 303 de passage font 363. Le mur d'en face fait 455. Il manque 455 - 363 = 92. Les photos montrent deux montants à étagères de chaque côté du passage, que je n'avais pas mesurés : 92 / 2 = 46 chacun. Un calcul sur la photo de l'arche place le bord du passage à 117 du coin, contre 60 + 46 = 106 attendus.

**Le mur de droite.** J'avais noté 104 pour son dernier morceau. Or 385 - 100 - 35 - 76 = 174. La photo donne 185, donc je garde 174.

**La rangée du fond.** 80 + 150 + 5 + 150 + 54 = 439, pour un mur de 455. Il manque 16. Je pars du mur de gauche, donc le passage à droite du poste 2 vaut 70 dans la scène et pas 54.

**Le mur du comptoir.** Mon croquis se lisait 177 ou 277, et le calcul sur photo penchait vers 177. La distance de 54 au mur tranche : 54 + 180 = 234, le comptoir ne tient pas devant un mur de 177.

**La longueur du hall.** Le mur de la porte donne 330 + 195 + 203 + 110 + 60 = 898. Le mur d'en face donne 277 + 46 + 303 + 46 + 160 + 138 + 59 = 1029. L'écart est de 131, trop grand pour une erreur de ruban : un morceau a été oublié ou compté deux fois. Je retiens 1029, parce que le couloir derrière ce mur confirme sa partie droite : 160 + 138 + 59 = 357 d'un côté, 270 + 70 + 15 = 355 de l'autre. L'écart ne touche ni le comptoir ni les postes.

Une chaîne de cotes ne prouve rien seule. Il en faut une deuxième, prise sur le mur d'en face, pour voir ce qu'on a oublié.

## Ce qui manque

Chaque cote a été prise une seule fois, et je n'ai pas mesuré les diagonales : je ne peux donc pas affirmer que les murs sont d'équerre. Il manque aussi une photo du ruban posé et l'épaisseur des murs.
