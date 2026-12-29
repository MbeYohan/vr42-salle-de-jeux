#include "etude.h"

#include "NKContainers/Utilities/NkSort.h"
#include "NKFileSystem/NkFile.h"
#include "NKLogger/NkLog.h"

using namespace nkentseu;
using math::NkVec3f;

namespace etude {

	namespace {
		const char *const kTitres = "personne,rang,mode,temps_s,collisions,mal_poses,distance_m,sauts,abandon,image_mediane_ms,images_lentes,inconfort\n";

		float32 AuSol(const NkVec3f &v) { return math::NkSqrt(v.x * v.x + v.z * v.z); }

		// Le début de la ligne d'un essai : il suffit à le reconnaître.
		NkString Debut(const Essai &e) { return NkString::Format("%s,%d,", e.personne.CStr(), (int)e.rang); }

		bool Refuser(const char *raison) {
			logger.Errorf("[VR42] etude : %s\n", raison);
			return false;
		}
	}

	bool Preparer(const char *chemin, const NkString &personne, const NkString &rang, const NkString &mode, Essai &essai) {
		essai.personne = personne;
		essai.mode = mode;
		if (personne.Size() != 2 || personne[0] != 'P' || personne[1] < '1' || personne[1] > '9') return Refuser("--etude attend P1 a P9");
		if (!rang.ToInt(essai.rang) || essai.rang < 1) return Refuser("--essai attend 1 pour le premier essai, 2 pour le second");
		if (mode != "continu" && mode != "saut") return Refuser("--mode attend continu ou saut");
		if (!NkFile::Exists(chemin)) return true;
		NkFile fichier;
		if (!fichier.Open(chemin)) return Refuser("etude/essais.csv ne s'ouvre pas, ferme-le dans Excel");
		const NkVector<NkString> lignes = fichier.ReadLines();
		for (usize i = 0; i < lignes.Size(); ++i)
			if (lignes[i].StartsWith(Debut(essai).CStr())) return Refuser("cet essai est deja dans etude/essais.csv, un essai refait prend le rang suivant");
		return true;
	}

	void Suivre(Essai &essai, float64 secondes, const NkVec3f &demande, const NkVec3f &obtenu) {
		if (essai.fini) return;
		const float32 voulu = AuSol(demande);
		if (!essai.commence && voulu < 0.001f) return; // tourner la tête ne lance pas le chrono
		essai.commence = true;
		essai.temps += secondes;
		essai.images.PushBack(secondes * 1000.0);
		essai.distance += AuSol(obtenu);
		// Rester appuyé contre un mur refuse un pas à chaque image : c'est une seule collision, comptée au début du contact.
		// En glissant, un pas passe parfois entre deux refus : le contact ne finit qu'après 0.3 s sans refus.
		if (AuSol(demande - obtenu) <= 0.001f) return;
		if (essai.dernierRefus < 0.0 || essai.temps - essai.dernierRefus > kFinContact) ++essai.collisions;
		essai.dernierRefus = essai.temps;
	}

	void NoterSaut(Essai &essai, bool refuse, float32 longueur) {
		if (essai.fini) return;
		essai.commence = true;
		if (refuse) {
			++essai.collisions;
			return;
		}
		++essai.sauts;
		essai.distance += longueur;
	}

	bool ToutPose(const NkVector<piece::Element> &salle, const interaction::Saisie &saisie) {
		for (usize i = 0; i < salle.Size(); ++i) {
			const piece::Element &m = salle[i];
			if (m.type != "manette") continue;
			if ((int32)i == saisie.tenu) return false;
			bool posee = false;
			for (usize k = 0; k < salle.Size() && !posee; ++k) {
				const piece::Element &e = salle[k];
				const float32 vide = (m.centre.y - m.taille.y * 0.5f) - (e.centre.y + e.taille.y * 0.5f); // entre l'étagère et le dessous de la manette
				// Même à cheval sur le bord, puisque la saisie accepte de la poser là : sinon l'essai ne finirait jamais.
				posee = e.type == "etagere" && math::NkFabs(m.centre.x - e.centre.x) < (m.taille.x + e.taille.x) * 0.5f &&
						math::NkFabs(m.centre.z - e.centre.z) < (m.taille.z + e.taille.z) * 0.5f && math::NkFabs(vide) < 0.01f;
			}
			if (!posee) return false;
		}
		return true;
	}

	void Terminer(Essai &essai, const NkVector<piece::Element> &salle, bool abandon) {
		essai.fini = true;
		essai.abandon = abandon;
		essai.malPoses = 0;
		for (usize i = 0; i < salle.Size(); ++i)
			if (salle[i].type == "manette" && interaction::EcartPlace(salle, salle[i]) > interaction::kTolerancePose) ++essai.malPoses;
	}

	NkString Ligne(const Essai &essai) {
		// Une image plus de 2 fois plus longue que la médiane est lente : elle allonge le temps sans que la personne y soit
		// pour rien.
		NkVector<float64> triees = essai.images;
		NkSort(triees.Data(), triees.Data() + triees.Size());
		const float64 mediane = triees.Empty() ? 0.0 : triees[(triees.Size() - 1) / 2];
		int32 lentes = 0;
		for (usize i = 0; i < triees.Size(); ++i)
			if (triees[i] > 2.0 * mediane) ++lentes;
		return Debut(essai) + NkString::Format("%s,%.3f,%d,%d,%.3f,%d,%s,%.3f,%d,\n", essai.mode.CStr(), essai.temps, (int)essai.collisions,
											   (int)essai.malPoses, (double)essai.distance, (int)essai.sauts, essai.abandon ? "oui" : "non",
											   mediane, (int)lentes);
	}

	bool Ecrire(const char *chemin, const Essai &essai) {
		if (!NkFile::Exists(chemin) && !NkFile::WriteAllText(chemin, kTitres)) return false;
		return NkFile::AppendAllText(chemin, Ligne(essai).CStr());
	}

} // namespace etude
