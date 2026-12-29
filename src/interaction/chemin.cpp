#include "chemin.h"

#include "NKFileSystem/NkFile.h"

using namespace nkentseu;
using math::NkVec3f;

namespace interaction {

	namespace {
		constexpr float32 kEcartMarques = 0.15f; // un repère tous les 15 cm marchés

		// La distance entre deux points, vue de dessus : la hauteur de la tête ne compte pas.
		float32 AuSol(const NkVec3f &a, const NkVec3f &b) {
			const float32 dx = b.x - a.x, dz = b.z - a.z;
			return math::NkSqrt(dx * dx + dz * dz);
		}

		piece::Element Repere(const char *type, const NkVec3f &p, float32 sol, float32 cote) {
			piece::Element e;
			e.type = type;
			e.nom = "repere";
			e.centre = { p.x, sol + 0.003f, p.z };
			e.taille = { cote, 0.006f, cote };
			return e;
		}
	}

	void Noter(Chemin &chemin, float64 temps, const NkVec3f &position, bool saut) {
		chemin.points.PushBack({ temps, position, saut });
	}

	float32 Distance(const Chemin &chemin) {
		float32 somme = 0.f;
		for (usize i = 1; i < chemin.points.Size(); ++i)
			if (!chemin.points[i].saut) somme += AuSol(chemin.points[i - 1].position, chemin.points[i].position);
		return somme;
	}

	int32 Sauts(const Chemin &chemin) {
		int32 n = 0;
		for (usize i = 0; i < chemin.points.Size(); ++i)
			if (chemin.points[i].saut) ++n;
		return n;
	}

	bool Ecrire(const char *fichier, const Chemin &chemin) {
		NkString texte = "temps_s,x_m,z_m,saut\n";
		for (usize i = 0; i < chemin.points.Size(); ++i) {
			const Point &p = chemin.points[i];
			texte += NkString::Format("%.4f,%.4f,%.4f,%d\n", p.temps, (double)p.position.x, (double)p.position.z, p.saut ? 1 : 0);
		}
		return NkFile::WriteAllText(fichier, texte.CStr());
	}

	void Marques(const Chemin &chemin, float32 sol, NkVector<piece::Element> &reperes) {
		NkVector<piece::Element> marques; // dans l'ordre du chemin
		float32 depuis = 0.f; // distance marchée depuis le dernier repère
		for (usize i = 0; i < chemin.points.Size(); ++i) {
			const Point &p = chemin.points[i];
			if (p.saut) {
				marques.PushBack(Repere("pose_permise", p.position, sol, 0.10f));
				depuis = 0.f;
				continue;
			}
			if (i > 0) depuis += AuSol(chemin.points[i - 1].position, p.position);
			if (i == 0 || depuis >= kEcartMarques) {
				marques.PushBack(Repere("pointeur", p.position, sol, 0.04f));
				depuis = 0.f;
			}
		}
		// Seuls les derniers sont gardés : le chemin d'une longue passation ne doit pas ralentir l'image.
		const usize debut = marques.Size() > (usize)kMarquesMax ? marques.Size() - (usize)kMarquesMax : 0;
		for (usize i = debut; i < marques.Size(); ++i) reperes.PushBack(marques[i]);
	}

} // namespace interaction
