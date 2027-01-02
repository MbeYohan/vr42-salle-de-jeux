#include "saut.h"

#include "deplacement.h"

using namespace nkentseu;
using math::NkVec3f;

namespace interaction {

	bool VisserSol(const NkVec3f &main, const NkVec3f &direction, float32 sol, NkVec3f &point) {
		// Un rayon qui descend à moins de 1 % de l'horizontale ne rencontrerait le sol qu'à l'infini.
		if (direction.y > -0.01f) return false;
		const float32 t = (sol - main.y) / direction.y; // la distance le long du rayon, puisque direction est de longueur 1
		if (t < 0.f || t > kPorteeSaut) return false;	// main sous le sol, ou sol trop loin
		point = { main.x + direction.x * t, sol, main.z + direction.z * t };
		return true;
	}

	namespace {
		// Chaque obstacle est agrandi de 1 cm de chaque côté pour la visibilité. Les murs sont sans épaisseur et se touchent
		// par leurs bords : un segment pile sur la jointure de deux murs passait entre les deux, à cause des arrondis.
		constexpr float32 kMarge = 0.01f;

		// Vrai si le segment a -> b coupe le rectangle o, agrandi de kMarge. Méthode des plaques : sur chaque axe, on garde la part du segment
		// (t de 0 à 1) qui est entre les deux bords. Si les deux parts ont un instant commun, le segment est dans le rectangle.
		bool Coupe(const piece::Obstacle &o, const NkVec3f &a, const NkVec3f &b) {
			float32 debut = 0.f, fin = 1.f;
			const float32 depart[2] = { a.x, a.z }, arrivee[2] = { b.x, b.z };
			const float32 bas[2] = { o.x0 - kMarge, o.z0 - kMarge }, haut[2] = { o.x1 + kMarge, o.z1 + kMarge };
			for (int32 axe = 0; axe < 2; ++axe) {
				const float32 d = arrivee[axe] - depart[axe];
				if (math::NkFabs(d) < 1e-6f) { // le segment ne bouge pas sur cet axe : il est dedans ou dehors, pour toujours
					if (depart[axe] < bas[axe] || depart[axe] > haut[axe]) return false;
					continue;
				}
				float32 t1 = (bas[axe] - depart[axe]) / d, t2 = (haut[axe] - depart[axe]) / d;
				if (t1 > t2) { const float32 t = t1; t1 = t2; t2 = t; }
				if (t1 > debut) debut = t1;
				if (t2 < fin) fin = t2;
				if (debut > fin) return false;
			}
			return true;
		}
	}

	bool ObstacleEntre(const NkVector<piece::Obstacle> &obstacles, const NkVec3f &a, const NkVec3f &b) {
		for (usize i = 0; i < obstacles.Size(); ++i)
			if (Coupe(obstacles[i], a, b)) return true;
		return false;
	}

	ResultatSaut Sauter(const NkVector<piece::Obstacle> &obstacles, const NkVec3f &depart, const NkVec3f &cible, NkVec3f &arrivee) {
		arrivee = depart;
		const NkVec3f ici = { cible.x, depart.y, cible.z }; // la tête reste à sa hauteur, seul le sol change
		if (!PositionLibre(obstacles, ici)) return ResultatSaut::Interdit;
		if (ObstacleEntre(obstacles, depart, ici)) return ResultatSaut::Cache;
		arrivee = ici;
		return ResultatSaut::Fait;
	}

} // namespace interaction
