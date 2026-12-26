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

} // namespace piece
