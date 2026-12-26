#include "deplacement.h"

using namespace nkentseu;
using math::NkVec3f;

namespace interaction {

	namespace {
		constexpr float32 kRayon = 0.20f;   // le joueur est un cercle de 40 cm : le passage derrière le comptoir en fait 49
		constexpr float32 kMorceau = 0.05f; // un pas plus long est coupé en morceaux de 5 cm au plus
	}

	bool PositionLibre(const NkVector<piece::Obstacle> &obstacles, const NkVec3f &position) {
		for (usize i = 0; i < obstacles.Size(); ++i) {
			const piece::Obstacle &o = obstacles[i];
			// Le point du rectangle le plus proche du joueur : on ramène sa position entre les deux bords.
			const float32 dx = position.x - math::NkClamp(position.x, o.x0, o.x1);
			const float32 dz = position.z - math::NkClamp(position.z, o.z0, o.z1);
			if (dx * dx + dz * dz < kRayon * kRayon) return false;
		}
		return true;
	}

	NkVec3f Avancer(const NkVector<piece::Obstacle> &obstacles, const NkVec3f &depart, const NkVec3f &pas) {
		// Sans cette découpe, une image lente donnerait un pas plus long que l'épaisseur d'un mur : seule
		// l'arrivée serait testée, et le joueur se retrouverait derrière.
		const float32 longueur = math::NkSqrt(pas.x * pas.x + pas.z * pas.z);
		const int32 n = (int32)(longueur / kMorceau) + 1;
		NkVec3f p = depart;
		for (int32 i = 0; i < n; ++i) {
			// x puis z, séparément : si un mur bloque x, le mouvement en z continue.
			const NkVec3f enX = { p.x + pas.x / (float32)n, p.y, p.z };
			if (PositionLibre(obstacles, enX)) p = enX;
			const NkVec3f enZ = { p.x, p.y, p.z + pas.z / (float32)n };
			if (PositionLibre(obstacles, enZ)) p = enZ;
		}
		p.y = depart.y + pas.y;
		return p;
	}

} // namespace interaction
