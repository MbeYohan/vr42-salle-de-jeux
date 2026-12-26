#include "saisie.h"

using namespace nkentseu;
using math::NkVec3f;
using piece::Element;

namespace interaction {

	namespace {
		constexpr float32 kPortee = 1.5f; // debout, il faut environ 1.05 m pour atteindre une étagère à 43 cm du sol
		constexpr float32 kAide = 0.03f;  // un petit objet se vise à 3 cm près
		constexpr float32 kPorteeTele = 8.f; // de la porte d'entrée à la télé 1, il y a 7 m

		// Où le rayon entre dans une boîte agrandie de marge : t est la distance, axe la face touchée (0 = x, 1 = y,
		// 2 = z). Sur chaque axe, le rayon est entre les deux faces pendant un intervalle ; il est dans la boîte
		// quand les trois intervalles se recouvrent.
		bool Toucher(const NkVec3f &o, const NkVec3f &d, const Element &e, float32 marge, float32 portee, float32 &t, int32 &axe) {
			const float32 origine[3] = { o.x, o.y, o.z }, sens[3] = { d.x, d.y, d.z };
			const float32 centre[3] = { e.centre.x, e.centre.y, e.centre.z };
			const float32 demi[3] = { e.taille.x * 0.5f + marge, e.taille.y * 0.5f + marge, e.taille.z * 0.5f + marge };
			float32 entree = 0.f, sortie = portee;
			axe = 1;
			for (int32 i = 0; i < 3; ++i) {
				const float32 ecart = centre[i] - origine[i];
				if (math::NkFabs(sens[i]) < 1e-6f) { // parallèle à ces deux faces : dedans ou dehors tout du long
					if (math::NkFabs(ecart) > demi[i]) return false;
					continue;
				}
				float32 a = (ecart - demi[i]) / sens[i], b = (ecart + demi[i]) / sens[i];
				if (a > b) { const float32 c = a; a = b; b = c; }
				if (a > entree) { entree = a; axe = i; }
				if (b < sortie) sortie = b;
			}
			t = entree;
			return entree <= sortie;
		}

		// Le premier solide sur le rayon : son numéro, ou -1. t vaut portee si rien n'est touché.
		int32 PremierSolide(const NkVector<Element> &solides, const NkVec3f &o, const NkVec3f &d, float32 portee, float32 &t, int32 &axe) {
			t = portee;
			axe = -1;
			int32 premier = -1;
			for (usize i = 0; i < solides.Size(); ++i) {
				float32 ti;
				int32 ai;
				if (Toucher(o, d, solides[i], 0.f, portee, ti, ai) && ti < t) { t = ti; axe = ai; premier = (int32)i; }
			}
			return premier;
		}

		// Vrai si les deux boîtes se recouvrent, vues de dessus. 1 mm de moins : se toucher n'est pas se recouvrir.
		bool RecouvreAuSol(const Element &a, const Element &b) {
			return math::NkFabs(a.centre.x - b.centre.x) < (a.taille.x + b.taille.x) * 0.5f - 0.001f &&
				   math::NkFabs(a.centre.z - b.centre.z) < (a.taille.z + b.taille.z) * 0.5f - 0.001f;
		}
		bool Recouvre(const Element &a, const Element &b) {
			return RecouvreAuSol(a, b) && math::NkFabs(a.centre.y - b.centre.y) < (a.taille.y + b.taille.y) * 0.5f - 0.001f;
		}
		// La main est à 50 cm de la tête, le corps s'arrête à 20 cm des murs : la main peut donc se trouver de l'autre
		// côté d'un mur, et y prendre quelque chose. Elle recule alors le long du bras, à 2 cm devant l'obstacle.
		NkVec3f ReculerMain(const NkVector<Element> &solides, const NkVec3f &tete, const NkVec3f &main) {
			const NkVec3f bras = main - tete;
			const float32 longueur = bras.Len();
			float32 t;
			int32 axe;
			if (PremierSolide(solides, tete, bras * (1.f / longueur), longueur, t, axe) < 0) return main;
			return tete + bras * ((t > 0.02f ? t - 0.02f : 0.f) / longueur);
		}
		float32 Dessus(const Element &e) { return e.centre.y + e.taille.y * 0.5f; }
	}

	void Viser(const NkVector<Element> &solides, NkVector<Element> &salle, const NkVec3f &tete, const NkVec3f &bout,
			   const NkVec3f &direction, Saisie &saisie) {
		const NkVec3f main = ReculerMain(solides, tete, bout);
		if (saisie.vise >= 0) salle[saisie.vise].vise = false;
		saisie.vise = -1;
		saisie.touche = false;
		saisie.permis = false;
		if (saisie.tenu >= 0) {
			salle[saisie.tenu].centre = main;
			salle[saisie.tenu].lacet = math::NkAtan2(-direction.x, -direction.z);
		}
		saisie.arrivee = main;
		float32 t;
		int32 axe;
		saisie.touche = PremierSolide(solides, main, direction, kPortee, t, axe) >= 0;
		saisie.arrivee = main + direction * t;
		if (saisie.tenu < 0) {
			// D'abord l'objet vraiment touché. L'aide de 3 cm ne sert que s'il n'y en a pas : sinon, en visant une manette
			// du fond du tiroir, on prendrait celle de devant.
			for (int32 essai = 0; essai < 2 && saisie.vise < 0; ++essai)
				for (usize i = 0; i < salle.Size(); ++i) {
					float32 ti;
					int32 ai;
					if (piece::EstObjet(salle[i]) && Toucher(main, direction, salle[i], essai * kAide, kPortee, ti, ai) && ti < t) {
						t = ti;
						saisie.vise = (int32)i;
					}
				}
			if (saisie.vise >= 0) salle[saisie.vise].vise = true;
			return;
		}

		// Contre une face verticale, l'objet recule de sa demi-taille : il se pose devant, pas dedans.
		Element pose = salle[saisie.tenu];
		pose.centre = saisie.arrivee;
		if (axe == 0) pose.centre.x -= (direction.x > 0.f ? 1.f : -1.f) * pose.taille.x * 0.5f;
		if (axe == 2) pose.centre.z -= (direction.z > 0.f ? 1.f : -1.f) * pose.taille.z * 0.5f;
		// Puis il descend sur ce qui se trouve dessous : le dessus le plus haut parmi ceux qui sont plus bas que lui.
		const float32 depart = pose.centre.y + 0.01f;
		float32 support = -1.f;
		for (usize i = 0; i < solides.Size(); ++i)
			if (RecouvreAuSol(pose, solides[i]) && Dessus(solides[i]) <= depart && Dessus(solides[i]) > support) support = Dessus(solides[i]);
		pose.centre.y = support + pose.taille.y * 0.5f;
		saisie.arrivee = pose.centre;
		// La place est refusée si l'objet y traverserait un meuble, un mur ou un autre objet.
		saisie.permis = support >= 0.f;
		for (usize i = 0; i < solides.Size(); ++i)
			if (Recouvre(pose, solides[i])) saisie.permis = false;
		for (usize i = 0; i < salle.Size(); ++i)
			if ((int32)i != saisie.tenu && piece::EstObjet(salle[i]) && Recouvre(pose, salle[i])) saisie.permis = false;
	}

	bool Cliquer(NkVector<Element> &salle, Saisie &saisie) {
		if (saisie.tenu < 0) {
			if (saisie.vise < 0) return false;
			saisie.tenu = saisie.vise;
			Element &objet = salle[saisie.tenu];
			objet.vise = false;
			// Un objet accroché debout contre un mur se couche dans la main : sa hauteur devient sa longueur.
			if (objet.taille.y > objet.taille.z) {
				const float32 hauteur = objet.taille.y;
				objet.taille.y = objet.taille.z;
				objet.taille.z = hauteur;
			}
			return true;
		}
		if (!saisie.permis) return false;
		salle[saisie.tenu].centre = saisie.arrivee;
		salle[saisie.tenu].lacet = 0.f;
		saisie.tenu = -1;
		return true;
	}

	const Element *Telecommander(const NkVector<Element> &solides, NkVector<Element> &salle, const NkVec3f &tete, const NkVec3f &bout,
								 const NkVec3f &direction, const Saisie &saisie) {
		if (saisie.tenu < 0 || salle[saisie.tenu].type != "telecommande") return nullptr;
		// Chaque télécommande n'agit que sur un type d'appareil. Les écrans de conduite, de type ecran, n'obéissent à aucune.
		const NkString eteint = salle[saisie.tenu].nom == "telecommande_clim" ? "climatiseur" : "tele", allume = eteint + "_allume";
		float32 t;
		int32 axe;
		const int32 premier = PremierSolide(solides, ReculerMain(solides, tete, bout), direction, kPorteeTele, t, axe);
		if (premier < 0) return nullptr;
		for (usize i = 0; i < salle.Size(); ++i) {
			if (salle[i].nom != solides[premier].nom) continue;
			if (salle[i].type != eteint && salle[i].type != allume) return nullptr;
			salle[i].type = salle[i].type == eteint ? allume : eteint;
			return &salle[i];
		}
		return nullptr;
	}

	float32 EcartPlace(const NkVector<Element> &salle, const Element &manette) {
		float32 ecart = 1000.f;
		for (usize i = 0; i < salle.Size(); ++i) {
			if (!salle[i].type.StartsWith("place")) continue;
			// La manette repose sur la place : on compare le bas de l'une au bas de l'autre.
			NkVec3f d = manette.centre - salle[i].centre;
			d.y = (manette.centre.y - manette.taille.y * 0.5f) - (salle[i].centre.y - salle[i].taille.y * 0.5f);
			if (d.Len() < ecart) ecart = d.Len();
		}
		return ecart;
	}

	int32 CompterPlaces(NkVector<Element> &salle, const Saisie &saisie) {
		int32 remplies = 0;
		for (usize i = 0; i < salle.Size(); ++i) {
			if (!salle[i].type.StartsWith("place")) continue;
			// Une seule place à la fois : EcartPlace cherche dans une liste qui ne contient qu'elle.
			NkVector<Element> place;
			place.PushBack(salle[i]);
			bool remplie = false;
			for (usize k = 0; k < salle.Size(); ++k)
				if ((int32)k != saisie.tenu && salle[k].type == "manette" && EcartPlace(place, salle[k]) <= kTolerancePose) remplie = true;
			salle[i].type = remplie ? "place_remplie" : "place";
			if (remplie) ++remplies;
		}
		return remplies;
	}

} // namespace interaction
