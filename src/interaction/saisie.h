// Prendre une manette, la poser, et vérifier qu'elle est à sa place.
#pragma once

#include "../piece/piece.h"

namespace interaction {

	// Ce que fait la main. Les numéros sont ceux des éléments de la salle, -1 pour aucun.
	struct Saisie {
		nkentseu::int32 visee = -1; // la manette que la main vide montre
		nkentseu::int32 tenue = -1; // la manette dans la main
		nkentseu::math::NkVec3f arrivee; // où la manette tenue se poserait, ou le point que la main vide montre
		bool permis = false;			 // vrai si elle peut se poser là
	};

	// À chaque image : un rayon part de la main, tout droit, sur 1.5 m au plus. Main vide, il cherche une manette.
	// Main pleine, il cherche où la poser, et la manette suit la main.
	void Viser(const nkentseu::NkVector<piece::Element> &solides, nkentseu::NkVector<piece::Element> &salle,
			   const nkentseu::math::NkVec3f &tete, const nkentseu::math::NkVec3f &main,
			   const nkentseu::math::NkVec3f &direction, Saisie &saisie);

	// Au clic : prend la manette visée, ou pose celle qui est tenue. Faux si rien ne s'est passé.
	bool Cliquer(nkentseu::NkVector<piece::Element> &salle, Saisie &saisie);

	// L'écart entre une manette et la place la plus proche, en mètres.
	nkentseu::float32 EcartPlace(const nkentseu::NkVector<piece::Element> &salle, const piece::Element &manette);

	// Compte les places qui ont leur manette, et leur donne le type place_remplie pour le dessin.
	nkentseu::int32 CompterPlaces(nkentseu::NkVector<piece::Element> &salle, const Saisie &saisie);

	// La tolérance : à moins de 5 cm de sa place, une manette est bien posée.
	constexpr nkentseu::float32 kTolerancePose = 0.05f;

} // namespace interaction
