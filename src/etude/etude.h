// Un essai de l'étude : le temps, la distance, les collisions, les objets mal posés, et sa ligne dans etude/essais.csv.
// Les règles sont celles de docs/PROTOCOLE.md.
#pragma once

#include "../interaction/saisie.h"

namespace etude {

	constexpr nkentseu::float64 kDureeMax = 600.0;		   // 10 minutes : au-delà, c'est un abandon
	constexpr nkentseu::float64 kDureeEntrainement = 60.0; // 1 minute dans la pièce vide
	constexpr nkentseu::float32 kDureeChemin = 10.f;	   // le chemin reste affiché 10 s à la fin de l'essai

	constexpr nkentseu::float64 kFinContact = 0.3;		   // 0.3 s sans pas refusé : le contact est fini

	struct Essai {
		nkentseu::NkString personne, mode; // P1 à P6 ; continu ou saut
		nkentseu::int32 rang = 0;		   // 1 pour le premier essai de la personne, 2 pour le second
		bool commence = false;			   // vrai dès le premier pas ou le premier saut
		bool fini = false;
		bool abandon = false;
		nkentseu::float64 temps = 0.0; // en secondes, depuis le premier pas ou le premier saut
		nkentseu::float32 distance = 0.f; // en mètres, au sol, sauts compris
		nkentseu::int32 collisions = 0, sauts = 0, malPoses = 0;
		nkentseu::float64 dernierRefus = -1.0; // quand un obstacle a refusé un pas pour la dernière fois, en secondes
		nkentseu::NkVector<nkentseu::float64> images; // la durée de chaque image de l'essai, en ms
	};

	// Vérifie les réglages d'un essai et les range. Faux si l'un d'eux est faux, ou si cet essai est déjà dans le fichier.
	bool Preparer(const char *chemin, const nkentseu::NkString &personne, const nkentseu::NkString &rang,
				  const nkentseu::NkString &mode, Essai &essai);

	// À chaque image : secondes depuis la précédente, pas demandé et pas obtenu. Le premier pas lance le chrono.
	void Suivre(Essai &essai, nkentseu::float64 secondes, const nkentseu::math::NkVec3f &demande,
				const nkentseu::math::NkVec3f &obtenu);

	// Un saut demandé, sur longueur mètres. Le premier lance le chrono, fait ou refusé, comme le premier pas. Un saut
	// refusé par un obstacle est une collision et ne déplace personne.
	void NoterSaut(Essai &essai, bool refuse, nkentseu::float32 longueur);

	// Vrai si chaque manette est posée sur une étagère, bien ou mal, et n'est plus dans la main.
	bool ToutPose(const nkentseu::NkVector<piece::Element> &salle, const interaction::Saisie &saisie);

	// Arrête l'essai et compte les manettes mal posées : à plus de 5 cm de toute place.
	void Terminer(Essai &essai, const nkentseu::NkVector<piece::Element> &salle, bool abandon);

	// La ligne du fichier. La dernière colonne, l'inconfort, reste vide : la personne la donne, on l'écrit à la main.
	nkentseu::NkString Ligne(const Essai &essai);

	// Ajoute la ligne à la fin du fichier, avec les titres s'il est nouveau. Faux si le fichier est bloqué.
	bool Ecrire(const char *chemin, const Essai &essai);

} // namespace etude
