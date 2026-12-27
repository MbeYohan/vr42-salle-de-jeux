#include "temps.h"

#include "NKContainers/String/NkStringUtils.h"
#include "NKFileSystem/NkFile.h"
#include "NKLogger/NkLog.h"

using namespace nkentseu;
using math::NkVec3f;

namespace temps {

	bool Charger(const char *chemin, NkVector<piece::Element> &salle, NkVector<Poste> &postes) {
		NkFile fichier;
		if (!fichier.Open(chemin)) {
			logger.Errorf("[VR42] postes : %s introuvable\n", chemin);
			return false;
		}
		const NkVector<NkString> lignes = fichier.ReadLines();
		for (usize i = 0; i < lignes.Size(); ++i) {
			NkVector<NkString> mots;
			string::NkSplitEach(lignes[i].CStr(), ' ', [&](NkStringView mot) { mots.PushBack(NkString(mot)); });
			if (mots.Empty() || mots[0].StartsWith('#')) continue;
			const piece::Element *tele = mots.Size() == 4 ? piece::Trouver(salle, mots[1].CStr()) : nullptr;
			Poste p;
			bool ok = tele != nullptr && mots[3].ToFloat(p.duree) && p.duree > 0.f;
			if (ok && mots[2] == "+z") p.avant = { 0.f, 0.f, 1.f };
			else if (ok && mots[2] == "-z") p.avant = { 0.f, 0.f, -1.f };
			else if (ok && mots[2] == "+x") p.avant = { 1.f, 0.f, 0.f };
			else if (ok && mots[2] == "-x") p.avant = { -1.f, 0.f, 0.f };
			else ok = false;
			if (!ok) {
				logger.Errorf("[VR42] postes : ligne %llu illisible : %s\n", (unsigned long long)(i + 1), lignes[i].CStr());
				return false;
			}
			p.nom = mots[0];
			p.reste = p.duree;
			// La droite de celui qui lit : il regarde à l'opposé de avant.
			p.droite = { p.avant.z, 0.f, -p.avant.x };
			// 5 cm au-dessus de la télé, dans son épaisseur. taille : la largeur suit droite, l'épaisseur suit avant.
			const bool lelongX = p.avant.z != 0.f;
			const float32 epaisseur = lelongX ? tele->taille.z : tele->taille.x;
			NkVec3f milieu = tele->centre;
			milieu.y += tele->taille.y * 0.5f + 0.05f + kHauteur * 0.5f;
			p.centre = milieu + p.avant * (epaisseur * 0.5f);
			p.affiche = (int32)salle.Size();
			salle.PushBack({ "affiche", NkString("affiche") + p.nom, milieu,
							 lelongX ? NkVec3f(kLargeur, kHauteur, epaisseur) : NkVec3f(epaisseur, kHauteur, kLargeur) });
			postes.PushBack(p);
		}
		return !postes.Empty();
	}

	namespace {
		// Combien de bips ont dû sonner quand il reste ce temps : 1 à la fin, puis 1 par seconde, kBips au plus.
		int32 Bips(float32 reste) {
			if (reste > 0.f) return 0;
			const int32 n = 1 + (int32)(-reste);
			return n < kBips ? n : kBips;
		}
	}

	void Appuyer(Poste &poste) {
		poste.lance = !poste.lance;
		poste.reste = poste.duree;
	}

	const char *TypeAffiche(const Poste &poste) {
		if (!poste.lance) return "affiche";
		return poste.reste > 0.f ? "affiche_allume" : "affiche_finie";
	}

	bool Ecouler(Poste &poste, float32 dt) {
		if (!poste.lance) return false;
		const int32 avant = Bips(poste.reste);
		poste.reste -= dt;
		return Bips(poste.reste) > avant;
	}

	NkString Ecrire(float32 reste) {
		if (reste <= 0.f) return "Fini";
		int32 secondes = (int32)reste;
		if ((float32)secondes < reste) ++secondes;
		return NkString::Format("%02d:%02d", (int)(secondes / 60), (int)(secondes % 60));
	}

} // namespace temps
