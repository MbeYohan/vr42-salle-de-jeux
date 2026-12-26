// Prendre une manette ou une télécommande, la poser, vérifier la place des manettes, allumer les télés et les clims.
#pragma once

#include "../piece/piece.h"

namespace interaction {

	// Ce que fait la main. Les numéros sont ceux des éléments de la salle, -1 pour aucun.
	struct Saisie {
		nkentseu::int32 vise = -1; // l'objet que la main vide montre
		nkentseu::int32 tenu = -1; // l'objet dans la main
		nkentseu::math::NkVec3f arrivee; // où l'objet tenu se poserait, ou le point que la main vide montre
		bool permis = false;			 // vrai si l'objet tenu peut se poser là
		bool touche = false;			 // vrai si le rayon rencontre quelque chose : sinon, pas de pointeur
	};

	// À chaque image : un rayon part de la main, tout droit, sur 1.5 m au plus. Main vide, il cherche un objet.
	// Main pleine, il cherche où la poser, et l'objet suit la main.
	void Viser(const nkentseu::NkVector<piece::Element> &solides, nkentseu::NkVector<piece::Element> &salle,
			   const nkentseu::math::NkVec3f &tete, const nkentseu::math::NkVec3f &main,
			   const nkentseu::math::NkVec3f &direction, Saisie &saisie);

	// Au clic : prend l'objet visé, ou pose celui qui est tenu. Faux si rien ne s'est passé.
	bool Cliquer(nkentseu::NkVector<piece::Element> &salle, Saisie &saisie);

	// Allume ou éteint l'appareil que la télécommande montre, à 8 m au plus. Chacune a les siens : les télés ou les
	// climatiseurs. Rend l'appareil, ou nullptr s'il n'y en a pas au bout du rayon ou si la main ne tient pas de
	// télécommande.
	const piece::Element *Telecommander(const nkentseu::NkVector<piece::Element> &solides, nkentseu::NkVector<piece::Element> &salle,
										const nkentseu::math::NkVec3f &tete, const nkentseu::math::NkVec3f &main,
										const nkentseu::math::NkVec3f &direction, const Saisie &saisie);

	// L'écart entre une manette et la place la plus proche, en mètres.
	nkentseu::float32 EcartPlace(const nkentseu::NkVector<piece::Element> &salle, const piece::Element &manette);

	// Compte les places qui ont leur manette, et leur donne le type place_remplie pour le dessin.
	nkentseu::int32 CompterPlaces(nkentseu::NkVector<piece::Element> &salle, const Saisie &saisie);

	// La tolérance : à moins de 5 cm de sa place, une manette est bien posée.
	constexpr nkentseu::float32 kTolerancePose = 0.05f;

} // namespace interaction
