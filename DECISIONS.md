# Décisions

## Semaine 2 (7 au 13 décembre 2026)

### Construire avec llvm-mingw plutôt qu'avec NKCode

Choix : Jenga 2.12.1 et llvm-mingw 18.1.8, sans NKCode. Je l'ai décidé le 13 décembre.

Problème : le kit R3D 1.1.0 ne se lie qu'avec clang 18 et libc++, et demande Jenga 2.12.0 ou plus. Ma machine avait Jenga 2.9.0 et aucun compilateur qui convienne. Le clang de MSYS2 installé chez moi (clang 22.1.8, `C:\msys64\clang64`) échoue à l'édition de liens : `duplicate symbol: std::__1::bad_function_call::~bad_function_call()`, défini à la fois dans `NKGLSlang.lib` et dans le `libc++.a` de MSYS2.

Option A : installer NKCode 1.7.2, l'éditeur du cours, qui embarque Jenga et le bon compilateur.

Option B : garder mon éditeur (Antigravity), mettre Jenga à jour et installer seulement llvm-mingw 18, que le LISEZMOI du kit accepte à la place du compilateur de NKCode (section 7).

Raison : l'option B installe le minimum et garde l'outil que je connais. Le kit et le build ne dépendent pas de l'éditeur. Le prix : `vr42.jenga` doit imposer la chaîne avec `usetoolchain("llvm-mingw")`, et chaque machine doit définir `LLVM_MINGW_BIN`.

Ce qui peut mentir : si `LLVM_MINGW_BIN` manque dans le terminal (par exemple un terminal ouvert avant le `setx`), Jenga ne trouve pas llvm-mingw et reprend le clang de MSYS2 sans le dire. L'erreur `duplicate symbol` revient alors. Le compilateur réellement utilisé se lit dans `Build/Obj/Release-Windows/VR42/chaine.jenga_chaine`.

### Juger la prédiction à l'instant qu'elle vise, pas à l'image suivante

Choix : chaque pose prédite est gardée avec son instant visé, et comparée à l'orientation mesurée à la première image qui suit cet instant. Je l'ai décidé le 13 décembre.

Problème : le simulateur NKXR prédit la pose pour 13.888 ms plus loin, la période de ses 72 Hz annoncés. Mon écran tourne à 144 Hz, une image toutes les 6.944 ms. Comparer la prédiction à l'image suivante la juge une image trop tôt.

Option A : comparer à l'image suivante, comme l'exercice 5 du sprint 7. Simple, une seule pose gardée.

Option B : garder les prédictions en attente avec leur instant visé, et ne les juger qu'une fois cet instant passé.

Raison : avec l'option A, la prédiction paraissait pire que rien, 5.988e-01 degré avec contre 4.167e-01 sans, sur un essai de 300 images. Avec l'option B, elle retire 60.3 % de l'erreur (MESURES.md). L'option A ne mesurait pas la prédiction, elle mesurait l'écart entre deux cadences. Le prix : une liste de prédictions en attente, et un retard de jugement d'environ 3.6 ms après l'instant visé, qui ajoute un peu d'erreur aux deux colonnes.

## Semaine 3 (14 au 20 décembre 2026)

### Choisir la taille des lettres à partir des pixels, pas d'un degré

Choix : une lettre du panneau doit couvrir 24 pixels à 1.5 m. Le programme en déduit sa hauteur, 63.7 mm. Je l'ai décidé le 20 décembre.

Problème : la règle du cours donne à une lettre un degré d'angle, soit la distance divisée par 57. Elle ne dépend pas de l'écran. Le simulateur, dans ma fenêtre de 1600 x 800, n'en a que 9.87 (journal du 20 décembre). Une lettre d'un degré n'y fait que 10 pixels, la limite entre « pénible » et « illisible ».

Option A : garder la règle d'un degré. Les lettres font 26 mm à 1.5 m, mais on les lit mal dans le simulateur.

Option B : partir des pixels voulus. Pour un petit angle, pixels = hauteur / distance x pixels par radian, donc hauteur = distance x pixels voulus / pixels par radian. 1.5 x 24 / 565.5 = 0.0637 m.

Raison : l'option B garde le panneau lisible sur l'écran où il est vraiment regardé. 24 pixels laissent une marge au-dessus du seuil de 20 du cours. Le prix : avec peu de pixels par degré, les lettres sont grandes et le panneau large (0.99 x 0.30 m pour deux lignes courtes). J'ai donc réduit le texte et agrandi la fenêtre. Sur un vrai casque à 20 pixels par degré, le même calcul rendrait des lettres deux fois plus petites, sans toucher au code.

Ce qui peut mentir : le calcul utilise les pixels par degré au centre de l'image. Vers les bords, l'angle d'un pixel change, et une lettre au bord de la vue n'a plus tout à fait 24 pixels.

## Semaine 4 (21 au 27 décembre 2026)

### Construire la salle avec des cotes estimées, sans attendre une seconde visite

Choix : la salle est construite maintenant, avec les cotes mesurées et, là où il en manque, des positions estimées sur photo. Chaque cote dit d'où elle vient dans docs/PIECE.md. Je l'ai décidé le 26 décembre.

Problème : je suis revenu de la game zone avec les murs et la taille des meubles, mais sans certaines positions, comme la distance des fauteuils aux télés. Deux chaînes de cotes du hall se contredisaient aussi, 898 contre 1029 : les photos ont montré ensuite un muret compté deux fois et un mur de 39 d'épaisseur.

Option A : attendre de retourner mesurer avant de coder. C'est ce que j'avais choisi à la semaine 2. La scène serait juste du premier coup, mais la pièce aux cotes a déjà 3 semaines de retard, et le déplacement et les objets l'attendent.

Option B : construire avec les valeurs disponibles, dans un fichier séparé du programme, et marquer celles qui sont estimées.

Raison : avec l'option B, une cote reprise au ruban change un nombre dans data/salle.txt, sans recompiler. Les murs, les télés et le comptoir sont là pour tester le déplacement. Le prix : les positions estimées sont justes à 10 cm près environ, alors que la scène doit l'être à 2 cm. Tant qu'elles ne sont pas reprises, je ne peux pas dire que toute la salle respecte la tolérance.

Ce qui peut mentir : le mètre virtuel compare la scène au relevé. Sur 6 cotes mesurées, il écrit « juste a 2 cm ». Il ne dit rien des positions estimées, parce qu'il n'y a pas de valeur au ruban pour les juger.

### Arrêter le joueur avec des rectangles au sol, sans NKCollision

Choix : chaque mur, meuble, fauteuil et barre de cage devient un rectangle vu de dessus. Le joueur est un cercle de 20 cm de rayon. La fonction `PositionLibre` refuse une place si le cercle touche un rectangle. Je l'ai décidé le 26 décembre.

Problème : le simulateur avance la tête sans connaître la salle. On traversait les murs, le comptoir et les fauteuils.

Option A : le kit NKCollision, avec ses formes en 3D et son monde de collision. Il gère des formes tournées et des objets qui bougent. Il n'est pas dans le kit R3D, il faudrait une dépendance de plus.

Option B : écrire le test nous-mêmes. Il cherche le point du rectangle le plus proche du joueur et compare la distance au rayon.

Raison : dans cette salle, tous les murs et les meubles sont droits et immobiles, un rectangle suffit. Le test tient en 4 lignes que nous savons expliquer. Le rayon vient de la salle : le passage pour entrer derrière le comptoir fait environ 49 cm, un joueur de 40 cm y entre. Le prix : la hauteur ne compte pas. Le joueur passe par-dessus ce qui fait moins de 20 cm, comme les casques posés au sol, et l'estrade de 30 cm l'arrête alors qu'on peut y monter en vrai.

Ce qui peut mentir : ne tester que l'arrivée. Les murs n'ont pas d'épaisseur, et une image lente peut donner un pas de 1.875 m (7.5 m/s avec Maj, pendant 0.25 s). L'arrivée est libre, mais de l'autre côté du mur. Le pas est donc coupé en morceaux de 5 cm. Le test `TestDeplacement` essaie 90 576 déplacements dans la salle : aucun ne traverse un obstacle. Sans la découpe, 5 015 finiraient là où l'on ne peut pas aller.

![En vert, les places où le centre du joueur peut aller](docs/images/places-permises.png)

### Prendre et poser une manette à distance, avec un rayon

Choix : un rayon part de la main, sur 1.5 m au plus. Un clic prend la manette visée, un second clic la pose là où le rayon arrive. Je l'ai décidé le 26 décembre.

Problème : la main du simulateur est accrochée à la tête, à 50 cm d'elle. Debout, elle ne descend pas assez pour toucher le tiroir à 80 cm du sol, ni l'étagère à 43 cm.

Option A : toucher la manette avec la main, et la lâcher en relâchant le bouton. C'est le geste réel, mais il faut s'accroupir avec la touche C à chaque manette, et garder le bouton appuyé pendant tout le trajet.

Option B : viser avec un rayon, et cliquer une fois pour prendre, une fois pour poser.

Raison : l'option B marche debout, et une personne qui n'a jamais utilisé l'application n'a qu'un geste à apprendre. Un rectangle montre où la manette va se poser : vert si la place est permise, rouge si elle toucherait un meuble ou une autre manette. Le prix : le geste est plus facile qu'en vrai.

Ce qui peut mentir : un rayon traverse tout si on ne l'arrête pas. Depuis le côté client, on aurait pris une manette à travers la façade du comptoir. La main peut aussi passer de l'autre côté d'un mur, puisque le corps s'arrête à 20 cm. La main recule donc devant l'obstacle, puis le rayon part de là et s'arrête au premier meuble. `TestSaisie` vérifie les deux cas. Une manette est bien posée à moins de 5 cm de sa place : cette tolérance est mon choix, pas une mesure.

Les 2 télécommandes se prennent de la même façon : la noire pour les télés, la blanche pour les climatiseurs. Un clic gauche allume ou éteint l'appareil visé, à 8 m au plus. Un mur l'empêche, y compris le mur au-dessus d'une arche.

Au début, il fallait toucher l'appareil avec le rayon de la main. En essayant, je devais changer de position plusieurs fois. La main est 31 cm à côté du regard : un climatiseur regardé au centre de l'image n'était jamais touché, 0 fois sur 440 regards calculés depuis toute la salle, et une télé 1560 fois sur 3912. Maintenant l'angle se mesure depuis la tête, avec 15 degrés de tolérance, comme l'infrarouge d'une vraie télécommande qui part en cône. L'appareil choisi devient jaune avant le clic. Le même calcul donne 440 sur 440 et 3904 sur 3912. Le prix : avec un vrai casque, on vise de la main, pas de la tête, et il faudra revoir ce choix.

La télécommande blanche se raccroche au mur : son support devient bleu quand il est vide, et viser à moins de 25 cm suffit. Les 2 écrans devant les sièges de conduite n'y répondent pas, ils ont leur propre télécommande. Je suppose que la blanche commande les 2 climatiseurs.

![À gauche, le tiroir : la manette visée est en jaune, la télécommande des télés est sur le comptoir. Au milieu, la télé 1 visée, entourée de jaune, et les 2 places vides en bleu. À droite, la télécommande des climatiseurs va retourner sur son support](docs/images/saisie-manettes.png)

### Les 4 postes : 3 PlayStation et le simulateur de conduite

Choix : un poste est un endroit où l'on paie du temps. Les postes 1, 2 et 3 sont les 3 télés de la salle PlayStation, le poste 4 est le simulateur de conduite. Je l'ai décidé le 27 décembre.

Problème : le sujet parle de 4 postes. Dans la vraie salle, 2 postes seulement reçoivent des manettes à l'ouverture, celles des 2 PS5.

Option A : inventer 2 postes PlayStation de plus, pour avoir 4 postes identiques. La scène ne serait plus la salle d'Ernest.

Option B : compter les endroits qui existent vraiment.

Raison : l'échelle 1 et la salle réelle sont le but du projet. Le prix : les 4 postes ne s'ouvrent pas avec les mêmes gestes, et les 4 manettes n'en équipent que 2.

Au-dessus de chaque poste, un panneau donne le temps payé : 15 min pour une PlayStation, 10 min pour un simulateur, comme dans la vraie salle. Le chrono est arrêté au départ, parce qu'à l'ouverture personne n'a encore payé. Main vide, on regarde le panneau et un clic gauche le lance ; un second clic l'arrête et le remet au temps payé. Dans la vraie salle, Ernest le lance sur sa tablette. Le panneau est vert quand le temps descend. À la fin, il devient rouge et le poste sonne : un bip par seconde, 10 au plus, placé dans l'espace à l'endroit du panneau. Un son continu fatiguerait tout le monde, un seul bip se raterait. Le bruit continu posé sur la télé 1 à la semaine 3 a disparu : il ne voulait rien dire.

Ce qui peut mentir : le texte est peint par-dessus l'image, il se lirait donc à travers les murs. Le programme ne l'écrit que si les deux bouts du panneau sont visibles depuis l'oeil. Les barres des cages ne comptent pas : le texte du poste 4 peut passer devant une barre.

![À gauche, le chrono du poste 1 vient d'être lancé, le poste 2 est arrêté. Au milieu, le poste 4 et ses volants. À droite, le tabouret derrière le comptoir](docs/images/temps-et-details.png)

### Garder la salle dans un JSON avec une empreinte

Choix : F5 écrit la place des 6 objets et la liste des appareils allumés dans data/arrangement.json. F9 les remet. Le fichier contient aussi une empreinte, un nombre calculé sur toute la salle. Je l'ai décidé le 27 décembre.

Option A : réécrire data/salle.txt avec les nouvelles places. Un seul fichier, mais on perd les cotes du relevé dès qu'on déplace une manette.

Option B : un second fichier, qui ne contient que ce qui bouge. La salle mesurée reste intacte.

Raison : avec l'option B, le relevé et le jeu ne se mélangent pas. J'ai pris le JSON du kit (NKSerialization) et pas son format binaire, parce qu'on peut l'ouvrir et le lire. Les nombres sont écrits avec 17 chiffres : l'écart après rechargement est de 0.000e+00 m.

Si le fichier est abîmé, le programme garde la salle actuelle, joue un son grave et écrit la raison au journal. Tout se fait sur une copie, qui ne remplace la salle que si son empreinte est la bonne. L'écriture passe par un fichier provisoire, renommé à la fin : si le programme s'arrête pendant qu'il écrit, l'ancienne sauvegarde n'est pas abîmée.

Ce qui peut mentir : un fichier lisible mais faux. Un seul chiffre changé reste du JSON correct et place une manette ailleurs. `TestSauvegarde` remplace un à un 595 caractères du fichier. Sans l'empreinte, 100 de ces fichiers donnaient une mauvaise salle sans rien dire. Avec elle, aucun. Le prix : corriger une cote dans data/salle.txt rend les anciennes sauvegardes inutilisables, et on ne peut pas modifier le fichier à la main.

Le programme ne recharge rien tout seul au démarrage. Pour l'étude, chaque personne doit commencer avec la même salle. Les chronos des postes et la place du joueur ne sont pas gardés.

### Compter un contact, pas chaque pas refusé

Choix : dans l'étude, une collision est un contact entier avec un obstacle. Il finit après 0.3 s sans pas refusé. Je l'ai décidé le 27 décembre, avant la première passation.

Option A : compter chaque pas refusé. Le plus simple, mais le programme en refuse un par image : 2 s contre un mur donneraient environ 288 collisions sur mon écran à 144 Hz, et 120 sur un écran à 60 Hz.

Option B : compter le début de chaque contact. Le nombre ne dépend plus de l'écran.

Raison : on veut savoir combien de fois la personne s'est cognée. Ma première version finissait le contact dès qu'un pas passait. `TestEtude` a montré son défaut : glisser le long d'une porte comptait 2 collisions, parce qu'un pas passe parfois entre deux refus. D'où les 0.3 s. Le prix : se cogner 2 fois en moins de 0.3 s ne compte qu'une fois.

Ce qui peut mentir : la fin de l'essai. Le programme acceptait de poser une manette à cheval sur le bord de l'étagère, mais l'étude ne la comptait pas comme posée. La personne aurait cru avoir fini, et le chrono aurait continué. Elle compte maintenant comme posée, et mal placée.

### Asseoir les joueurs là où la tâche reste faisable

Choix : 4 clients assis, 2 au poste 3 et 2 dans le hall. Ils sont dans `data/joueurs.txt`, ajouté à la salle pendant l'étude ou avec `--joueurs`. Je l'ai décidé le 28 décembre.

Option A : les mettre dans `data/salle.txt`. Un seul fichier, mais la salle d'Ernest à l'ouverture est vide : ils ne seraient pas à leur place.

Option B : un fichier à part. La salle mesurée reste la salle mesurée.

Raison : les clients ne sont pas un relevé. Leur taille est choisie, un adulte de 0.45 de large, 1.30 de haut assis et 0.70 du dos aux pieds. Je laisse vides les postes 1 et 2, ceux que la personne prépare. Au poste 3, les jambes ferment le passage devant la télé : il reste 27 cm, et le joueur en prend 40. Le programme n'a reçu aucune règle de déplacement en plus : un client est une boîte de la salle, `PositionLibre` la refuse comme un meuble.

Ce qui peut mentir : un client pourrait rendre la tâche impossible sans qu'on le voie. `TestDeplacement` refait donc tout son parcours avec eux : le tiroir et les étagères des télés 1 et 2 restent accessibles, et aucun des 89 424 déplacements essayés ne traverse un obstacle. Autre piège : une manette pouvait se poser sur la tête d'un client. C'est refusé, et `TestSaisie` le vérifie.

Le 29 décembre, j'ai refait leur dessin : un membre arrondi par os, une tête ronde, une tenue par client. Leurs boîtes n'ont pas bougé, donc les obstacles de l'étude sont les mêmes. Un corps qui dépasse de sa boîte mentirait, puisqu'on passerait au travers : j'ai vérifié que les 77 parties calculées tiennent dedans. Aucune manette dans leurs mains, un participant essaierait de la prendre. Les habits évitent le jaune, le vert et le bleu vif, qui sont les couleurs des repères. Prix sur mon Acer Nitro (Intel UHD, Vulkan) : le travail médian par image passe de 1.139 à 1.234 ms, le temps d'image reste à 6.9 ms.

![Les joueurs du poste 3, puis ceux du hall, vus de face](docs/images/joueurs-assis.png)

### Sauter en lâchant E, et couper la marche pendant l'étude

Choix : tenir E montre un disque au sol, vert ou rouge, et lâcher E fait sauter. Pendant un essai en mode saut, ZQSD ne fait plus rien. Je l'ai décidé le 29 décembre, en branchant le saut écrit par mon binôme.

Option A : sauter dès qu'on appuie. Un geste de moins, mais la personne découvre après coup qu'elle a mal visé.

Option B : montrer le point, puis sauter quand on lâche. On corrige sa visée avant.

Raison : l'étude compare deux déplacements, pas la chance de la première visée. Mon binôme proposait la touche Espace. Le simulateur s'en sert déjà pour monter la tête, donc j'ai pris E. J'ai aussi bloqué Espace et C pendant l'étude, dans les deux modes : une personne qui monte verrait par-dessus les meubles.

La règle du point caché est de mon binôme. `PositionLibre` ne regarde que l'arrivée, et le sol derrière un mur est libre. Sur sa grille de 16 761 points, elle seule aurait permis 10 036 sauts à travers un mur ou un meuble.

Ce qui peut mentir : la distance. Sans la longueur des sauts, tout essai en mode saut donnerait 0 m. Elle est donc comptée. `TestEtude` fait le trajet entier en 10 sauts, de l'entrée au tiroir puis aux télés 1 et 2, avec les joueurs assis : 29.171 m.

![Le disque vert : on arrivera là en lâchant E](docs/images/saut.png)

### Mener chaque passation avec un script

Choix : `etude/passation.py` pose les questions, lance l'entraînement et l'essai de chaque mode, puis note l'inconfort. Je l'ai décidé le 29 décembre, avant la première passation.

Option A : taper les 4 commandes et remplir les fichiers à la main. Rien à écrire, mais une erreur d'ordre ou de rang perd les données d'une personne, et elle ne peut pas recommencer : elle connaît la salle.

Option B : un script Python, sans bibliothèque. Il lit la consigne dans `docs/PROTOCOLE.md`, donc la phrase lue est celle du protocole.

Raison : 6 personnes, 2 modes et 4 lancements chacune font 24 occasions de se tromper. Le script reprend où il s'est arrêté, et la personne ne voit pas ses résultats dans le terminal.

Ce qui peut mentir : un programme qui change entre deux personnes. Les temps se suivraient dans le même tableau sans venir de la même version. Le script calcule une empreinte de `VR42.exe` et des fichiers de la salle, l'écrit avec chaque personne et prévient si elle change. Mon premier essai se trompait aussi de phrase : « Saut : » est écrit deux fois dans le protocole, et il lisait la définition du mode au lieu de la commande. `passation_test.py` l'a montré.
