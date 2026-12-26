// Le déplacement du joueur : tous les modes demandent à PositionLibre s'ils ont le droit d'aller quelque part.
#pragma once

#include "../piece/piece.h"

namespace interaction {

	// Vrai si un joueur debout tient à cette place sans toucher un obstacle. La hauteur ne compte pas.
	bool PositionLibre(const nkentseu::NkVector<piece::Obstacle> &obstacles, const nkentseu::math::NkVec3f &position);

	// Déplacement continu : part de depart, avance de pas tant que la place est libre, et rend la place atteinte.
	// Contre un obstacle, le joueur glisse le long au lieu de rester collé.
	nkentseu::math::NkVec3f Avancer(const nkentseu::NkVector<piece::Obstacle> &obstacles,
									const nkentseu::math::NkVec3f &depart, const nkentseu::math::NkVec3f &pas);

} // namespace interaction
