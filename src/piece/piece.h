// La pièce : l'inventaire lu dans data/salle.txt, et le mètre virtuel qui vérifie les cotes.
#pragma once

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKMath/NkFunctions.h"
#include "NKMath/NKMath.h"

namespace piece {

	// Un mur, un meuble, une télé... : une boîte posée dans la salle, en mètres.
	struct Element {
		nkentseu::NkString type, nom;
		nkentseu::math::NkVec3f centre;
		nkentseu::math::NkVec3f taille; // largeur (x), hauteur (y), profondeur (z)
		nkentseu::float32 lacet = 0.f; // angle autour de la verticale, en radians : seulement pour un objet tenu
		bool vise = false;			   // vrai si la main montre cet objet ou cet appareil : il est dessiné en jaune
	};

	// Une cote du relevé que la scène doit respecter : l'écart entre deux éléments, le long de x ou de z.
	struct Cote {
		const char *a, *b;
		char axe; // 'x' ou 'z'
		nkentseu::float32 releve; // en mètres, lu au ruban
	};

	// Ce qui arrête un joueur : une boîte vue de dessus, donc un rectangle au sol, en mètres.
	struct Obstacle {
		nkentseu::float32 x0, x1, z0, z1;
	};

	// Lit l'inventaire. Faux si le fichier est absent, ou si une ligne n'est ni un commentaire ni un élément.
	bool Charger(const char *chemin, nkentseu::NkVector<Element> &elements);

	// L'élément qui porte ce nom, ou nullptr s'il n'existe pas.
	const Element *Trouver(const nkentseu::NkVector<Element> &elements, const char *nom);

	// Le mètre virtuel : tend un ruban entre les faces en regard des deux éléments de la cote.
	// debut et fin sont les deux bouts du ruban. Faux si un des deux éléments manque.
	bool Mesurer(const nkentseu::NkVector<Element> &elements, const Cote &cote, nkentseu::math::NkVec3f &debut,
				 nkentseu::math::NkVec3f &fin);

	// Les obstacles de la salle : les murs, les portes fermées, les meubles, les fauteuils, les barres des cages.
	nkentseu::NkVector<Obstacle> Obstacles(const nkentseu::NkVector<Element> &elements);

	// Les pavés pleins d'un meuble creux (le comptoir, le tiroir, une étagère et sa console, le haut d'une arche), ajoutés à la suite de
	// morceaux. Faux si l'élément n'est pas creux. Le dessin et la saisie s'en servent tous les deux.
	bool Morceaux(const Element &e, nkentseu::NkVector<Element> &morceaux);

	// Vrai pour une télé ou un climatiseur allumé : le type du fichier, suivi de _allume.
	bool EstAllume(const Element &e);

	// Vrai pour ce qui se prend à la main : les manettes et les télécommandes.
	bool EstObjet(const Element &e);

	// Les volumes sur lesquels un objet se pose et qui cachent ce qui est derrière, avec le sol.
	nkentseu::NkVector<Element> Solides(const nkentseu::NkVector<Element> &elements);

} // namespace piece
