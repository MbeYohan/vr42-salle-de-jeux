#include "piece.h"

#include "NKContainers/String/NkStringUtils.h"
#include "NKFileSystem/NkFile.h"
#include "NKLogger/NkLog.h"

using namespace nkentseu;

namespace piece {

	bool Charger(const char *chemin, NkVector<Element> &elements) {
		NkFile fichier;
		if (!fichier.Open(chemin)) {
			logger.Errorf("[VR42] salle : %s introuvable, lancer le programme depuis la racine du depot\n", chemin);
			return false;
		}
		const NkVector<NkString> lignes = fichier.ReadLines();
		for (usize i = 0; i < lignes.Size(); ++i) {
			NkVector<NkString> mots;
			// Pour chaque mot de la ligne, la fonction entre accolades est appelée ; [&] lui donne accès à mots.
			string::NkSplitEach(lignes[i].CStr(), ' ', [&](NkStringView mot) { mots.PushBack(NkString(mot)); });
			if (mots.Empty() || mots[0].StartsWith('#')) continue;
			float32 v[6];
			bool ok = mots.Size() == 8;
			for (usize k = 0; ok && k < 6; ++k) ok = mots[k + 2].ToFloat(v[k]);
			if (!ok) {
				logger.Errorf("[VR42] salle : ligne %llu illisible : %s\n", (unsigned long long)(i + 1), lignes[i].CStr());
				return false;
			}
			elements.PushBack({ mots[0], mots[1], { v[0], v[1], v[2] }, { v[3], v[4], v[5] } });
		}
		return !elements.Empty();
	}

	const Element *Trouver(const NkVector<Element> &elements, const char *nom) {
		for (usize i = 0; i < elements.Size(); ++i)
			if (elements[i].nom == nom) return &elements[i];
		return nullptr;
	}

	bool Mesurer(const NkVector<Element> &elements, const Cote &cote, math::NkVec3f &debut, math::NkVec3f &fin) {
		const Element *a = Trouver(elements, cote.a), *b = Trouver(elements, cote.b);
		if (a == nullptr || b == nullptr) return false;
		// Le ruban est tendu à la hauteur et à la place du premier élément, le long d'un seul axe.
		debut = a->centre;
		fin = a->centre;
		if (cote.axe == 'x') {
			const float32 sens = b->centre.x > a->centre.x ? 1.f : -1.f;
			debut.x = a->centre.x + sens * a->taille.x * 0.5f;
			fin.x = b->centre.x - sens * b->taille.x * 0.5f;
		} else {
			const float32 sens = b->centre.z > a->centre.z ? 1.f : -1.f;
			debut.z = a->centre.z + sens * a->taille.z * 0.5f;
			fin.z = b->centre.z - sens * b->taille.z * 0.5f;
		}
		return true;
	}

	bool EstAllume(const Element &e) { return e.type.EndsWith("_allume"); }
	bool EstObjet(const Element &e) { return e.type == "manette" || e.type == "telecommande"; }

	NkVector<Obstacle> Obstacles(const NkVector<Element> &elements) {
		// Un joueur debout enjambe ce qui est plus bas que 20 cm et passe sous ce qui commence plus haut que 1.80 m.
		constexpr float32 kEnjambe = 0.20f, kPasseDessous = 1.80f;
		constexpr float32 kBarre = 0.07f; // l'épaisseur des barres d'une cage
		NkVector<Obstacle> obstacles;
		for (usize i = 0; i < elements.Size(); ++i) {
			const Element &e = elements[i];
			if (e.centre.y + e.taille.y * 0.5f < kEnjambe || e.centre.y - e.taille.y * 0.5f > kPasseDessous) continue;
			// La boîte d'une arche contient le passage : ses montants et son muret, eux, sont des éléments à part.
			// Les planches inclinées sont au-dessus du muret.
			if (e.type == "arche" || e.type == "planche") continue;
			// Un objet bouge, et sa place n'est qu'un repère.
			if (EstObjet(e) || e.type == "place" || e.type == "support") continue;
			// Le tabouret remplit le couloir de 49 cm derrière le comptoir. En vrai on le pousse du pied.
			if (e.type == "tabouret") continue;
			const float32 x0 = e.centre.x - e.taille.x * 0.5f, x1 = e.centre.x + e.taille.x * 0.5f;
			const float32 z0 = e.centre.z - e.taille.z * 0.5f, z1 = e.centre.z + e.taille.z * 0.5f;
			if (e.type == "cage") { // vide au milieu, ouverte seulement du côté de z minimal
				obstacles.PushBack({ x0, x0 + kBarre, z0, z1 });
				obstacles.PushBack({ x1 - kBarre, x1, z0, z1 });
				obstacles.PushBack({ x0, x1, z1 - kBarre, z1 });
			} else if (e.type == "cage_cote") { // ouverte du côté de x maximal et de z maximal, avec un poteau au coin
				obstacles.PushBack({ x0, x0 + kBarre, z0, z1 });
				obstacles.PushBack({ x0, x1, z0, z0 + kBarre });
				obstacles.PushBack({ x1 - kBarre, x1, z1 - kBarre, z1 });
			} else obstacles.PushBack({ x0, x1, z0, z1 });
		}
		return obstacles;
	}

	namespace {
		// Un pavé de l'élément e, donné par ses deux coins en fractions de la boîte de e (0 = un bord, 1 = l'autre).
		Element Pave(const Element &e, const math::NkVec3f &a, const math::NkVec3f &b) {
			const math::NkVec3f coin = e.centre - e.taille * 0.5f, m = (a + b) * 0.5f, d = b - a;
			return { e.type, e.nom, { coin.x + m.x * e.taille.x, coin.y + m.y * e.taille.y, coin.z + m.z * e.taille.z },
					 { d.x * e.taille.x, d.y * e.taille.y, d.z * e.taille.z } };
		}
	}

	bool Morceaux(const Element &e, NkVector<Element> &morceaux) {
		if (e.nom == "comptoir") {
			// La façade vers le hall (z maximal), deux côtés, une tablette en haut, un plan de travail à 80 cm.
			const float32 plan = 0.80f / e.taille.y;
			morceaux.PushBack(Pave(e, { 0.f, 0.f, 0.92f }, { 1.f, 1.f, 1.f }));
			morceaux.PushBack(Pave(e, { 0.f, 0.f, 0.f }, { 0.025f, 1.f, 0.92f }));
			morceaux.PushBack(Pave(e, { 0.975f, 0.f, 0.f }, { 1.f, 1.f, 0.92f }));
			morceaux.PushBack(Pave(e, { 0.025f, 0.97f, 0.5f }, { 0.975f, 1.f, 0.92f }));
			morceaux.PushBack(Pave(e, { 0.025f, plan - 0.03f, 0.1f }, { 0.975f, plan, 0.92f }));
		} else if (e.type == "tiroir") { // les 4 bords, le fond est le plan de travail
			morceaux.PushBack(Pave(e, { 0.f, 0.f, 0.f }, { 0.03f, 1.f, 1.f }));
			morceaux.PushBack(Pave(e, { 0.97f, 0.f, 0.f }, { 1.f, 1.f, 1.f }));
			morceaux.PushBack(Pave(e, { 0.03f, 0.f, 0.f }, { 0.97f, 1.f, 0.05f }));
			morceaux.PushBack(Pave(e, { 0.03f, 0.f, 0.95f }, { 0.97f, 1.f, 1.f }));
		} else if (e.type == "etagere") {
			// La planche, puis la console, vers le bout gauche quand on regarde la télé : une PS5 debout
			// (39 x 10.4 x 26 cm, taille publiée), ou la PS4 à plat au poste 3 (taille à l'oeil).
			morceaux.PushBack(e);
			const float32 dessus = e.centre.y + e.taille.y * 0.5f;
			if (e.taille.x > e.taille.z)
				morceaux.PushBack({ e.type, e.nom, { e.centre.x - 0.17f, dessus + 0.195f, e.centre.z }, { 0.104f, 0.39f, 0.26f } });
			else morceaux.PushBack({ e.type, e.nom, { e.centre.x, dessus + 0.025f, e.centre.z }, { 0.26f, 0.05f, 0.28f } });
		} else if (e.type == "arche") {
			// Le mur au-dessus de la courbe, en 32 marches d'angle égal. La courbe est une demi-ellipse.
			const bool lelongX = e.taille.x > e.taille.z;
			for (int32 i = 0; i < 32; ++i) {
				const float32 t0 = math::NK_PI_F * (float32)i / 32.f, t1 = math::NK_PI_F * (float32)(i + 1) / 32.f;
				const float32 u0 = 0.5f - 0.5f * math::NkCos(t0), u1 = 0.5f - 0.5f * math::NkCos(t1); // le long de l'arche, 0 à 1
				const float32 v0 = 0.94f * math::NkSin(t0), v1 = 0.94f * math::NkSin(t1);			  // la hauteur de la courbe
				const float32 v = v0 > v1 ? v0 : v1;
				morceaux.PushBack(lelongX ? Pave(e, { u0, v, 0.f }, { u1, 1.f, 1.f }) : Pave(e, { 0.f, v, u0 }, { 1.f, 1.f, u1 }));
			}
		} else return false;
		return true;
	}

	NkVector<Element> Solides(const NkVector<Element> &elements) {
		NkVector<Element> solides;
		solides.PushBack({ "sol", "sol", { -6.62f, -0.05f, 0.85f }, { 13.3f, 0.1f, 9.4f } });
		for (usize i = 0; i < elements.Size(); ++i) {
			const Element &e = elements[i];
			// La boîte d'une cage est surtout du vide. Un objet bouge : la saisie le traite à part.
			if (e.type == "planche" || e.type == "cage" || e.type == "cage_cote") continue;
			if (EstObjet(e) || e.type == "place" || e.type == "support") continue;
			if (!Morceaux(e, solides)) solides.PushBack(e);
		}
		return solides;
	}

} // namespace piece
