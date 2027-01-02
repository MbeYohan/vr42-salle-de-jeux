// Le saut : la personne vise un point du sol avec la main et y apparaît d'un coup, sans glisser.
// Il passe par PositionLibre, comme le déplacement continu : un point dans un meuble, un mur ou un joueur assis est refusé.
// Et la personne doit voir le point : un mur ou un meuble entre sa tête et lui le cache. Sans cette règle, PositionLibre
// laisserait sauter derrière un mur, ou dehors, puisque le sol y est libre.
#pragma once

#include "../piece/piece.h"

namespace interaction {

	// Ce qui arrive à un saut.
	enum class ResultatSaut {
		Fait,	   // la personne est arrivée au point visé
		PasDeSol,  // le rayon de la main ne rencontre pas le sol : il va vers le haut, à l'horizontale, ou trop loin
		Interdit,  // le point visé est dans un obstacle : la personne n'a pas bougé
		Cache,	   // le point est libre, mais un obstacle est entre la tête et lui : la personne n'a pas bougé
	};

	// Jusqu'où la main peut viser, en mètres. Plus loin, le rayon ne trouve pas de sol : pas de saut.
	constexpr nkentseu::float32 kPorteeSaut = 8.f;

	// Le point du sol que montre la main : le rayon part de main, dans la direction (de longueur 1), et coupe le plan y = sol.
	// Faux si le rayon ne descend pas, ou si le point est à plus de kPorteeSaut de la main.
	bool VisserSol(const nkentseu::math::NkVec3f &main, const nkentseu::math::NkVec3f &direction, nkentseu::float32 sol,
				   nkentseu::math::NkVec3f &point);

	// Vrai si un obstacle coupe le segment de a à b, vu de dessus. La hauteur ne compte pas : un meuble bas cache aussi.
	// Chaque obstacle compte pour 1 cm de plus de chaque côté : une visée pile sur la jointure de deux murs est cachée.
	bool ObstacleEntre(const nkentseu::NkVector<piece::Obstacle> &obstacles, const nkentseu::math::NkVec3f &a,
					   const nkentseu::math::NkVec3f &b);

	// Le saut : depart est la position de la tête, cible le point du sol visé. La tête garde sa hauteur.
	// arrivee reçoit le point d'arrivée si le saut est fait, depart sinon. Le même appel sert à colorer le repère avant de
	// sauter : le résultat dit si le saut serait fait.
	ResultatSaut Sauter(const nkentseu::NkVector<piece::Obstacle> &obstacles, const nkentseu::math::NkVec3f &depart,
						const nkentseu::math::NkVec3f &cible, nkentseu::math::NkVec3f &arrivee);

} // namespace interaction
