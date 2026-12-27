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
| 3 | Arche PlayStation, de ce mur jusqu'au muret | 303 | [arche](images/poste-3-et-arche.jpg) |
| 4 | Comptoir : longueur x largeur x hauteur | 180 x 84 x 124 | [comptoir](images/comptoir.jpg) |
| 5 | Comptoir : distance au mur de la fenêtre | 54 | [hall](images/hall-comptoir.jpg) |
| 6 | Tiroir des manettes : hauteur depuis le sol | 80 | [tiroir](images/tiroir-manettes.jpg) |
| 7 | Salle PlayStation, mur des télés 1 et 2 | 455 | [postes 1 et 2](images/postes-1-et-2.jpg) |
| 8 | Salle PlayStation, mur de la télé 3 | 385 | [poste 3](images/poste-3-et-arche.jpg) |
| 9 | Grande télé : largeur x hauteur | 95 x 53 | [poste 1](images/etagere-poste-1.jpg) |
| 10 | Écart entre les télés 1 et 2 | 91 | [postes 1 et 2](images/postes-1-et-2.jpg) |
| 11 | Étagère de console : largeur | 60 | [poste 1](images/etagere-poste-1.jpg) |
| 12 | Étagère : hauteur depuis le sol, puis distance à l'écran | 43, puis 57 | [poste 1](images/etagere-poste-1.jpg) |
| 13 | Fauteuil : largeur, assise, hauteur totale | 74, 48, 67 | [poste 3](images/poste-3-et-arche.jpg) |
| 14 | Deux fauteuils collés | 150 | [poste 3](images/poste-3-et-arche.jpg) |
| 15 | Premier fauteuil du poste 1 au mur de gauche | 80 | [postes 1 et 2](images/postes-1-et-2.jpg) |
| 16 | Passage entre le poste 3 et la rangée du fond | 70 | [poste 3](images/poste-3-et-arche.jpg) |
| 17 | Grande fenêtre : largeur x hauteur, à 80 du sol | 150 x 130 | [poste 3](images/poste-3-et-arche.jpg) |
| 18 | Ouvertures du mur de droite : couloir, mur, porte | 100, 35, 76 | [mur](images/mur-aux-deux-passages.jpg) |
| 19 | Porte principale : largeur x hauteur | 195 x 215 | [hall](images/hall-comptoir.jpg) |
| 20 | Estrade des simulateurs : hauteur | 30 | [simulateurs](images/simulateurs.jpg) |
| 21 | Arche des simulateurs : largeur de chaque montant | 60 | [photo et scène](images/photo-et-scene.jpg) |
| 22 | Petite télé : largeur x hauteur | 70 x 43 | [photo et scène](images/photo-et-scene.jpg) |
| 23 | Siège de conduite : assise, hauteur totale | 30, 100 | [simulateurs](images/simulateurs.jpg) |

Les murs sont ramenés à une seule hauteur, 250. C'est un choix : je ne reproduis pas les différences de plafond.

## Les positions

L'origine est le coin au sol entre le mur de la fenêtre et le mur du comptoir. z va vers la porte d'entrée, donc la salle PlayStation est en z négatif. x va vers la droite quand on entre, donc toute la salle est en x négatif. Le fichier [data/salle.txt](../data/salle.txt) reprend ces positions en mètres.

| Élément | x | z | D'où vient la position |
|---|---|---|---|
| Comptoir, bout côté arche | -234 à -54 | 20 à 104 | x mesuré, z estimé sur photo |
| Comptoir, bout côté fenêtre, plus court | -54 | 49 à 104 | estimée sur photo, l'entrée passe derrière |
| Simulateur de montagnes russes, près de l'arche | -1098 à -1008 | 450 à 540 | taille et place estimées sur photo, à 20 cm près |
| Simulateur de montagnes russes, dernière cage | -1248 à -1158 | 52 à 142 | taille et place estimées sur photo, à 20 cm près |
| Salle PlayStation | -672 à -217 | -385 à 0 | déduite : 277 - 60 = 217, puis 217 + 455 = 672 |
| Fauteuils du poste 1 | -447 à -297 | -295 à -245 | x mesuré, z estimé |
| Fauteuils du poste 2 | -602 à -452 | -295 à -245 | x mesuré, z estimé |
| Fauteuils du poste 3 | -347 à -297 | -175 à -25 | estimée, passage de 70 mesuré |
| Télé 1 | -401 à -306 | -385 | estimée, écart de 91 mesuré |
| Télé 2 | -587 à -492 | -385 | estimée, écart de 91 mesuré |
| Télé 3 | -217 | -115 à -20 | estimée |
| Mur de l'arche des simulateurs | -937 à -898 | 0 à 355 | déduite de deux chaînes de cotes, voir plus bas |
| Cages du hall, près de la fenêtre | -310 à 0 | 235 à 355 | 150 et 20 mesurés, le reste estimé sur photo |
| Cages du hall, entre la porte principale et l'arche | -898 à -530 | 235 à 355 | estimée sur photo, elles touchent le mur de l'arche |
| Cages des simulateurs | -1325 à -937 | 14 à 555 | largeurs mesurées : 203 et 185, puis 184, 177 et 180 |
| Fauteuil de l'arche, côté hall | -898 à -848 | 2 à 76 | estimée sur photo |
| Fauteuil de l'arche, côté simulateurs | -987 à -937 | 302 à 376 | estimée sur photo |
| Les 12 autres télés : 4 sur les cages du hall, 5 aux simulateurs dont les 2 écrans de conduite, 3 dans les petites pièces | | | tailles mesurées, places estimées sur photo |
| Climatiseur du hall, au-dessus de la fenêtre | -22 à 0 | 4 à 96 | taille et place estimées sur photo |
| Climatiseur des simulateurs | -1325 à -1303 | 460 à 552 | estimée sur photo, vue de loin, la moins sûre |
| 5 casques VR, au sol dans le couloir, dont 1 dans sa boîte | -857 à -742 | -84 à -44 | estimée sur photo |
| Tiroir ouvert du comptoir, avec 4 manettes PS5 | -225 à -175 | 53 à 81 | hauteur de 80 mesurée, côté arche observé sur place, centimètres et taille estimés |
| Télécommande des télés, posée sur le comptoir à 124 | -217 à -213 | 78 à 98 | sur le comptoir, observé sur place, centimètres et taille estimés sur photo |
| Télécommande des climatiseurs, au mur vert, de 125 à 142 de haut | -84 à -78 | 0 à 2 | taille et place estimées sur 2 photos, avec un support mural simplifié |
| Places des manettes, 2 par étagère, sous les télés 1 et 2 | -350 à -334 et -536 à -520 | -382 à -358 | estimées sur photo, à droite de la console |
| Porte scellée au bout du couloir | -1012 à -942 | -100 | largeur mesurée, elle ne s'ouvre pas |

Une position estimée vient d'un calcul sur les photos, avec une télé de 95 et le comptoir de 180 comme règles. Elle est juste à 10 cm près environ. La scène doit l'être à 2 cm : ces positions restent à reprendre au ruban, et le fichier de la salle change sans que le programme change.

La manette PS5 n'a pas été mesurée. Ses dimensions sont celles d'une fiche publiée : environ 16.0 x 6.6 x 10.6 (largeur, hauteur, profondeur), sans la plus grande saillie. Source : [PSU, DualSense specifications](https://psu.com/news/dualsense-wireless-controller-specifications-guide).

## La scène reproduit les cotes

![La salle dans le simulateur, vue de la porte d'entrée](images/salle-simulateur.png)

J'ai placé la caméra du simulateur à l'endroit de mes photos, avec le même champ de vision. À gauche la photo, à droite la scène :

![Deux photos de la salle et la scène vue du même endroit](images/photo-et-scene.jpg)

Le programme lit la salle dans data/salle.txt et dessine chaque meuble avec quelques pavés. Seuls les simulateurs de montagnes russes sont ronds : un profil tourne autour d'un axe, comme sur un tour de potier. Les couleurs sont choisies à l'œil sur les photos. La touche M montre un mètre virtuel, en jaune : il est tendu entre deux éléments et affiche sa longueur. La hauteur de la deuxième porte du hall n'est pas mesurée, je l'ai mise à 215 comme la porte principale. Au démarrage, il compare 6 cotes au ruban. Journal du 26 décembre 2026, Acer Nitro AN515-57 :

```
[VR42] metre : comptoir - mur_fenetre : ruban 0.540 m, scene 0.540 m, ecart 5.960e-08 m, juste a 2 cm
[VR42] metre : mur_comptoir - muret_arche : ruban 3.030 m, scene 3.030 m, ecart 2.384e-07 m, juste a 2 cm
[VR42] metre : mur_fenetre - montant_simu_1 : ruban 8.980 m, scene 8.980 m, ecart 9.537e-07 m, juste a 2 cm
[VR42] metre : tele1 - tele2 : ruban 0.910 m, scene 0.910 m, ecart 1.788e-07 m, juste a 2 cm
[VR42] metre : poste1 - mur_tele3 : ruban 0.800 m, scene 0.800 m, ecart 5.960e-08 m, juste a 2 cm
[VR42] metre : poste1 - poste3 : ruban 0.700 m, scene 0.700 m, ecart 5.960e-08 m, juste a 2 cm
```

Les écarts de l'ordre de 1e-07 m viennent de l'arrondi en float32. J'ai vérifié que le mètre sait dire non : avec le montant de l'arche décalé de 5 cm dans le fichier, il écrit `ruban 8.980 m, scene 9.030 m, ecart 5.000e-02 m, FAUX`.

Ce que ce contrôle ne dit pas : il compare la scène au relevé, pas à la vraie salle. Une cote mal lue au ruban passe sans alerte, et un meuble oublié aussi. C'est la comparaison avec les photos qui m'a montré les cages, les fauteuils et les télés qui manquaient.

## Là où le relevé mentait

**L'arche PlayStation.** Côté salle PlayStation, 60 de mur et 303 de passage font 363. Le mur d'en face fait 455. Il manque 455 - 363 = 92. J'ai d'abord cru à deux montants de 46, un de chaque côté. Les photos montrent un montant à étagères à un bout, sous la courbe, et un muret blanc à l'autre bout. Les 92 sont la longueur du muret : un calcul sur photo place son bout à 584 du mur de la fenêtre, pour 277 + 303 = 580 au ruban.

**Le mur de droite.** J'avais noté 104 pour son dernier morceau. Or 385 - 100 - 35 - 76 = 174. La photo donne 185, donc je garde 174.

**La rangée du fond.** 80 + 150 + 5 + 150 + 54 = 439, pour un mur de 455. Il manque 16. Je pars du mur de gauche, donc le passage à droite du poste 2 vaut 70 dans la scène et pas 54.

**Le mur du comptoir.** Mon croquis se lisait 177 ou 277, et le calcul sur photo penchait vers 177. La distance de 54 au mur tranche : 54 + 180 = 234, le comptoir ne tient pas devant un mur de 177.

**La salle en miroir.** Dans ma première version du repère, x allait vers l'arche. Avec y vers le haut et z vers la porte, ce repère est gauche, alors que NKXR attend un repère droit. La salle aurait été construite en miroir, le comptoir du mauvais côté, avec toutes ses cotes justes : le mètre virtuel n'aurait rien vu. Une distance ne distingue pas une pièce de son reflet, il faut aussi vérifier un côté. Ici, en entrant, la fenêtre et la télé 3 sont à droite.

**L'arrière du comptoir.** J'avais estimé 50 entre le comptoir et le mur vert. En ajoutant le climatiseur, j'ai comparé la scène à une photo prise depuis l'arche : le comptoir y était décalé d'une trentaine de centimètres. Ses 4 coins, calculés sur cette photo, donnent un arrière à 21 ou 22 du mur. Je mets 20, et cette distance est la première à reprendre au ruban, parce que le tiroir des manettes est là.

**L'entrée du comptoir.** Je l'avais dessiné profond de 84 aux deux bouts. Avec 20 derrière, personne ne pouvait y entrer. Les photos montrent un comptoir en U : le bout côté fenêtre ne fait que 55 environ, ce qui laisse un passage d'environ 49 le long du mur vert, après les 54 mesurés le long de la fenêtre. Une cote juste ne suffit pas, il faut aussi vérifier qu'on peut passer.

**La longueur du hall.** Le mur de la porte donne 330 + 195 + 203 + 110 + 60 = 898. Pour le mur d'en face, j'avais d'abord trouvé 277 + 303 + 92 + 160 + 138 + 59 = 1029, donc 131 de trop. Le muret était compté deux fois : les 160 partent de son début, pas de sa fin. Sans lui, 277 + 303 + 160 + 138 + 59 = 937. Il reste 937 - 898 = 39 : c'est l'épaisseur du mur de l'arche des simulateurs. Le premier mur s'arrête à sa face côté hall, le second à sa face côté simulateurs. Deux photos le confirment : 887 pour la première face, 938 pour la seconde.

Le signe était sur les photos depuis le début : la cage du hall touche l'arche, et mon plan laissait 149 entre les deux.

Une chaîne de cotes ne prouve rien seule. Il en faut une deuxième, prise sur le mur d'en face, pour voir ce qu'on a oublié.

## Ce qui manque

Chaque cote a été prise une seule fois, et je n'ai pas mesuré les diagonales : je ne peux donc pas affirmer que les murs sont d'équerre. Il manque aussi une photo du ruban posé, l'épaisseur du mur de l'arche au ruban, et la hauteur de la deuxième porte du hall.

Trois détails sont placés sur photo seulement. Les 4 télés des cages penchent de 22 degrés vers l'avant : le calcul sur une photo donne entre 20 et 25 pour deux d'entre elles, et je l'applique aux deux autres. Les volants des sièges 1 et 2 ont leur centre à 95 du sol, le siège 3 n'en a pas. Le tabouret derrière le comptoir est juste à 20 près. Il remplit le couloir de 49 : dans la scène, le joueur passe au travers, parce qu'en vrai on le pousse du pied.
