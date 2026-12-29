// Le chemin de la tête au sol : une position horodatée à chaque image. On en tire la distance, le nombre de sauts,
// un fichier pour l'étude (etude/chemins/) et des repères à poser au sol pour que la personne voie par où elle est passée.
#pragma once

#include "../piece/piece.h"

namespace interaction {

	// Un instant du chemin.
	struct Point {
		nkentseu::float64 temps;		   // en secondes depuis le premier pas de l'essai
		nkentseu::math::NkVec3f position; // la tête, en mètres ; seuls x et z comptent
		bool saut;						   // vrai si la personne est arrivée ici en sautant
	};

	struct Chemin {
		nkentseu::NkVector<Point> points;
	};

	// Ajoute un point à la fin du chemin.
	void Noter(Chemin &chemin, nkentseu::float64 temps, const nkentseu::math::NkVec3f &position, bool saut);

	// La distance parcourue au sol, en mètres. Un saut n'est pas une distance marchée : il n'est pas compté.
	nkentseu::float32 Distance(const Chemin &chemin);

	// Le nombre de points où la personne est arrivée en sautant.
	nkentseu::int32 Sauts(const Chemin &chemin);

	// Écrit un fichier temps_s,x_m,z_m,saut, un point par ligne. Faux si le fichier ne s'écrit pas.
	// Le dossier doit exister (NkDirectory::CreateRecursive).
	bool Ecrire(const char *fichier, const Chemin &chemin);

	// Au plus ce nombre de repères sont dessinés : les plus récents. Chacun coûte un pavé à chaque image.
	constexpr nkentseu::int32 kMarquesMax = 300;

	// Les repères du chemin, posés sur le sol (hauteur sol), ajoutés à la suite de reperes : un petit pavé bleu tous les 15 cm
	// marchés, un pavé vert plus grand à chaque arrivée de saut.
	void Marques(const Chemin &chemin, nkentseu::float32 sol, nkentseu::NkVector<piece::Element> &reperes);

} // namespace interaction
