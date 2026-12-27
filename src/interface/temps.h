// Le temps payé de chaque poste : lu dans data/postes.txt, écrit au-dessus de sa télé, avec une sonnerie à la fin.
#pragma once

#include "../piece/piece.h"

namespace temps {

	// Un poste et son panneau. reste est en secondes. Il continue sous 0 : c'est depuis combien de temps c'est fini.
	struct Poste {
		nkentseu::NkString nom;
		nkentseu::math::NkVec3f centre; // le milieu de la face du panneau
		nkentseu::math::NkVec3f avant;	// vers qui le lit
		nkentseu::math::NkVec3f droite; // le sens de l'écriture
		nkentseu::float32 duree; // le temps payé, celui du fichier
		nkentseu::float32 reste;
		bool lance = false;		 // au démarrage le chrono est arrêté : personne n'a encore payé
		nkentseu::int32 affiche; // le numéro du panneau dans la salle
	};

	constexpr nkentseu::float32 kLargeur = 0.80f, kHauteur = 0.45f; // le panneau, en mètres
	constexpr nkentseu::int32 kBips = 10;							 // un bip par seconde quand le temps est fini

	// Lit les postes et ajoute leur panneau à la salle. Faux si le fichier est absent ou si une ligne est fausse.
	bool Charger(const char *chemin, nkentseu::NkVector<piece::Element> &salle, nkentseu::NkVector<Poste> &postes);

	// Arrêté : lance le chrono. En marche ou fini : l'arrête et le remet au temps payé.
	void Appuyer(Poste &poste);

	// Le type de son panneau, qui choisit sa couleur : arrêté noir, en marche vert, fini rouge.
	const char *TypeAffiche(const Poste &poste);

	// Fait passer dt secondes, si le chrono est lancé. Vrai s'il faut jouer un bip maintenant.
	bool Ecouler(Poste &poste, nkentseu::float32 dt);

	// "12:05", ou "Fini". Arrondi à la seconde du dessus : "00:00" ne s'affiche jamais avant la fin.
	nkentseu::NkString Ecrire(nkentseu::float32 reste);

} // namespace temps
