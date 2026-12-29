// Le rendu plein de la salle : une image 3D par oeil. Repris de mon exercice 9 du sprint 6 (les deux images).
#pragma once

#include "NKRenderer/NkRenderer.h"
#include "NKXR/NKXR.h"
#include "piece.h"

namespace piece {

	// Un oeil : son moteur 3D et l'image où il dessine. Un moteur par oeil, pour que la caméra du second
	// n'écrase pas celle du premier avant que la carte graphique ait dessiné.
	struct Oeil {
		nkentseu::renderer::NkRenderer *moteur = nullptr;
		nkentseu::renderer::NkOffscreenTarget *image = nullptr;
		nkentseu::renderer::NkMeshHandle cube;		   // le cube d'un mètre, avec la lumière peinte sur ses faces
		nkentseu::renderer::NkMeshHandle coque; // les deux formes rondes des simulateurs de montagnes russes
		nkentseu::renderer::NkMeshHandle pied;
		nkentseu::renderer::NkMeshHandle galette; // l'assise ronde du tabouret
		nkentseu::renderer::NkMeshHandle anneau;  // le cercle d'un volant
		nkentseu::renderer::NkMeshHandle membre;  // les clients assis : bras, jambes, tronc
		nkentseu::renderer::NkMeshHandle boule;	  // leur tête et leurs mains
		nkentseu::renderer::NkMatInstHandle materiau; // vide avec --pbr : le kit prend alors son matériau par défaut
	};

	// Crée le moteur et l'image d'un oeil, en pixels. rEcran est le renderer de la fenêtre. Faux si c'est refusé.
	// pbr : calcule la lumière à chaque pixel avec le matériau par défaut du kit, au lieu de la lumière peinte.
	bool CreerOeil(nkentseu::NkIDevice *device, nkentseu::renderer::NkRenderer *rEcran, nkentseu::uint32 largeur,
				   nkentseu::uint32 hauteur, const char *nom, bool pbr, Oeil &oeil);

	// Dessine la salle et les repères de la saisie dans l'image de l'oeil, avec sa position, son orientation et son
	// champ de vision.
	void DessinerSalle(Oeil &oeil, nkentseu::NkICommandBuffer *cmd, const nkentseu::xr::NkXrView &vue,
					   const nkentseu::NkVector<Element> &salle, const nkentseu::NkVector<Element> &reperes);

} // namespace piece
