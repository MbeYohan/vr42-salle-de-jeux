# Protocole de l'étude

Nous comparons deux modes de déplacement, le déplacement continu et le saut, sur la même tâche chronométrée : préparer les quatre postes de la salle avec le matériel rangé dans l'armoire. 6 personnes font la tâche une fois avec chaque mode.

Ce protocole est commité avant la première passation. Nous ne le modifions plus ensuite. Une erreur découverte pendant les passations s'écrit dans docs/ETUDE.md, comme erreur, sans retoucher ce fichier. Le hash du commit de ce protocole sera noté dans docs/ETUDE.md.

## Ce que nous cherchons à savoir

Avec quel mode une personne qui n'a jamais utilisé l'application prépare-t-elle les quatre postes le plus vite, avec le moins de collisions et d'erreurs de pose, et le moins d'inconfort ?

## Les deux modes

Déplacement continu : la personne glisse dans la salle au clavier (Z avant, S arrière, Q et D sur les côtés), à vitesse constante, et tourne la tête à la souris.

Saut : la personne vise un point du sol et y apparaît d'un coup, sans glisser. Elle tourne la tête à la souris.

Les deux modes passent par la même fonction qui dit si une position est permise. Les joueurs assis, les tables, les murs et l'armoire sont des obstacles. Un déplacement continu s'arrête contre eux. Un saut vers un point interdit est refusé. Aucun des deux modes ne contourne cette fonction : sinon la comparaison avantagerait celui qui traverse.

## Les personnes

6 personnes, désignées P1 à P6 dans les données. Aucune ne suit ANI-IA-5089, aucune n'a utilisé l'application avant. 6 et pas 5 : avec l'ordre alterné, 3 commencent par le continu et 3 par le saut. Avec 5, un ordre serait favorisé.

Pour chaque personne, nous notons avant la passation : son âge, sa filière ou son métier, sa main dominante, son habitude des jeux vidéo (jamais, parfois, souvent) et si elle a déjà porté un casque de réalité virtuelle. Nous notons aussi ce qui rapproche les personnes entre elles (même famille, même filière, même âge) : avec 6 personnes, un échantillon trop semblable limite ce qu'on peut conclure.

Chaque personne accepte oralement, avant de commencer, que ses résultats soient gardés dans le dépôt sous son code P1 à P6, sans son nom.

## Le déroulement d'une passation

Durée prévue : 20 à 30 minutes. Toutes les passations se font sur la même machine, celle de Yohan (Acer Nitro AN515-57, écran à 144 Hz, voir MESURES.md), dans le simulateur, sans casque. Même machine, même écran et même version du programme pour toutes les personnes : un temps mesuré sur une autre machine ne se compare pas. Nous notons le commit du programme utilisé.

1. Nous lisons la consigne (plus bas), mot pour mot.
2. Premier mode : 1 minute d'entraînement libre dans une pièce vide, sans objets, pour apprendre les commandes de ce mode. Puis l'essai chronométré dans la salle de jeux.
3. La personne donne sa note d'inconfort pour cet essai.
4. Deuxième mode : 1 minute d'entraînement libre dans la pièce vide, puis l'essai chronométré.
5. La personne donne sa note d'inconfort pour ce second essai.

Ordre des modes : P1, P3 et P5 commencent par le continu. P2, P4 et P6 commencent par le saut. Le second essai profite de la salle déjà vue : l'alternance répartit cet avantage entre les deux modes.

Même départ pour chaque essai : debout à l'entrée de la salle, tourné vers l'intérieur, l'armoire fermée et tout le matériel rangé à sa place d'origine. La salle, l'armoire et la place du matériel sont les mêmes à chaque essai.

## La consigne, lue mot pour mot

« Tu es dans une salle de jeux qui va ouvrir. Dans l'armoire, il y a le matériel des quatre postes. Ton travail : prendre chaque objet dans l'armoire et le poser à sa place, à son poste. Le chrono démarre quand tu bouges pour la première fois et s'arrête quand le dernier objet est posé. Va aussi vite que tu peux, sans te presser au point de mal poser. Tu peux arrêter à tout moment si tu ne te sens pas bien. »

Ce que nous ne disons pas : quel mode nous pensons le meilleur, l'ordre dans lequel préparer les postes, le temps des autres personnes.

Pendant l'essai, nous ne parlons pas, sauf pour répéter la consigne si la personne le demande. Si elle bloque plus de 30 secondes sur une commande, nous redisons la commande une fois, et nous le notons.

## Ce que nous mesurons

Le programme mesure, pour chaque essai :
- le temps, en secondes, du premier mouvement à la pose du dernier objet ;
- le nombre de collisions : chaque déplacement refusé par un obstacle compte une fois ;
- le nombre d'objets mal posés à la fin : hors de la tolérance de leur emplacement, ou posés au mauvais poste ;
- le chemin : la position de la tête au sol, horodatée, à chaque image ; la distance parcourue s'en déduit ;
- le nombre de sauts, pour le mode saut.

Nous notons à la main, pour chaque essai :
- la note d'inconfort de la personne, de 0 (aucun) à 10 (je veux arrêter), à la question « Sur 10, à quel point tu t'es senti mal pendant ce déplacement ? » ;
- un abandon : la personne arrête, ou l'essai dépasse 10 minutes ;
- ce que la personne dit spontanément, tel quel ;
- qui de nous deux a mené la passation.

## Les données

Toutes les données brutes vont dans le dossier etude/ du dépôt, telles quelles, fautes comprises, jamais lissées :
- etude/essais.csv : une ligne par essai (personne, rang de l'essai, mode, temps, collisions, objets mal posés, distance, sauts, abandon, inconfort) ;
- etude/chemins/ : un fichier de positions horodatées par essai ;
- etude/personnes.csv : les renseignements notés avant chaque passation ;
- etude/notes.md : ce que la personne a dit et ce qui s'est passé d'inattendu.

Un essai raté (programme qui plante, ralentissement, interruption extérieure) reste dans les données avec une note. Nous ne le refaisons pas sans l'écrire.

## Ce qui peut fausser la comparaison

- Une personne qui joue souvent aux jeux vidéo connaît déjà le déplacement au clavier : le continu peut la favoriser.
- Le second essai profite de la salle vue au premier : l'alternance de l'ordre le compense en moyenne, pas pour chaque personne.
- Un ralentissement du programme pendant un essai allonge le temps sans rapport avec le mode : le programme écrit son temps d'image, et nous vérifions qu'aucun essai n'a d'images lentes avant de comparer.
- Celui de nous deux qui mène la passation peut influencer la personne sans le vouloir : la consigne est lue mot pour mot, et nous notons qui a mené chaque passation.
- Avec 6 personnes, une différence de temps entre les modes peut venir de l'échantillon. Nous dirons jusqu'où les chiffres permettent de conclure.
