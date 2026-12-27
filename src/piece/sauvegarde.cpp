#include "sauvegarde.h"

#include "NKFileSystem/NkFile.h"
#include "NKLogger/NkLog.h"
#include "NKSerialization/JSON/NkJSONReader.h"
#include "NKSerialization/JSON/NkJSONWriter.h"

using namespace nkentseu;

namespace piece {

	namespace {
		constexpr int32 kVersion = 1; // à augmenter si le contenu du fichier change

		// L'élément qui porte ce nom, modifiable, ou nullptr.
		Element *Chercher(NkVector<Element> &salle, const NkString &nom) {
			for (usize i = 0; i < salle.Size(); ++i)
				if (salle[i].nom == nom) return &salle[i];
			return nullptr;
		}

		bool Refuser(const char *chemin, const char *raison) {
			logger.Infof("[VR42] sauvegarde : %s refuse, %s. La salle n'a pas change\n", chemin, raison);
			return false;
		}
	}

	// FNV-1a : à chaque octet, un ou exclusif puis une multiplication. Un seul octet différent change tout le résultat.
	uint32 Empreinte(const NkVector<Element> &salle) {
		uint32 h = 2166136261u;
		const auto ajouter = [&](uint32 octet) { h = (h ^ (octet & 0xFFu)) * 16777619u; };
		for (usize i = 0; i < salle.Size(); ++i) {
			const Element &e = salle[i];
			if (e.type.StartsWith("affiche")) continue; // le temps payé ne fait pas partie de l'arrangement
			for (const char *c = e.nom.CStr(); *c != 0; ++c) ajouter((uint32)*c);
			ajouter(EstAllume(e) ? 1u : 0u);
			const float32 v[6] = { e.centre.x, e.centre.y, e.centre.z, e.taille.x, e.taille.y, e.taille.z };
			for (int32 k = 0; k < 6; ++k) {
				const uint32 n = (uint32)(int32)(v[k] * 10000.f + (v[k] < 0.f ? -0.5f : 0.5f)); // au dixième de millimètre
				for (uint32 decalage = 0; decalage < 32; decalage += 8) ajouter(n >> decalage);
			}
		}
		return h;
	}

	bool Enregistrer(const char *chemin, const NkVector<Element> &salle) {
		NkVector<NkArchive> objets, allumes;
		for (usize i = 0; i < salle.Size(); ++i) {
			const Element &e = salle[i];
			NkArchive a; // une suite de paires clé et valeur, que le kit sait écrire en JSON
			a.SetString("nom", e.nom.CStr());
			if (EstObjet(e)) {
				a.SetFloat32("x", e.centre.x);
				a.SetFloat32("y", e.centre.y);
				a.SetFloat32("z", e.centre.z);
				objets.PushBack(a);
			} else if (EstAllume(e) && !e.type.StartsWith("affiche")) allumes.PushBack(a);
		}
		NkArchive fichier;
		fichier.SetInt32("version", kVersion);
		fichier.SetUInt32("empreinte", Empreinte(salle));
		fichier.SetObjectArray("objets", objets);
		fichier.SetObjectArray("allumes", allumes);
		// On écrit à côté, puis on renomme : une coupure de courant pendant l'écriture n'abîme pas l'ancien fichier.
		const NkString provisoire = NkString(chemin) + ".tmp";
		if (!NkFile::WriteAllText(provisoire.CStr(), NkJSONWriter::WriteArchive(fichier).CStr())) return false;
		if (NkFile::Exists(chemin) && !NkFile::Delete(chemin)) return false; // sous Windows, Move n'écrase pas
		return NkFile::Move(provisoire.CStr(), chemin);
	}

	bool Recharger(const char *chemin, NkVector<Element> &salle) {
		if (!NkFile::Exists(chemin)) return Refuser(chemin, "il n'existe pas");
		NkArchive fichier;
		if (!NkJSONReader::ReadArchive(NkFile::ReadAllText(chemin).View(), fichier)) return Refuser(chemin, "ce n'est pas du JSON complet");
		int32 version = 0;
		uint32 empreinte = 0;
		if (!fichier.GetInt32("version", version) || version != kVersion) return Refuser(chemin, "sa version n'est pas la bonne");
		if (!fichier.GetUInt32("empreinte", empreinte)) return Refuser(chemin, "il n'a pas d'empreinte");

		// Tout se fait sur une copie : la vraie salle ne change qu'à la fin, si tout est bon.
		NkVector<Element> copie = salle;
		for (usize i = 0; i < copie.Size(); ++i) {
			Element &e = copie[i];
			e.vise = false;
			e.lacet = 0.f;
			if (e.type == "tele_allume") e.type = "tele";
			if (e.type == "climatiseur_allume") e.type = "climatiseur";
		}
		NkVector<NkArchive> objets, allumes;
		if (!fichier.GetObjectArray("objets", objets) || !fichier.GetObjectArray("allumes", allumes)) return Refuser(chemin, "une liste manque");
		NkString nom;
		for (usize i = 0; i < objets.Size(); ++i) {
			Element *e = objets[i].GetString("nom", nom) ? Chercher(copie, nom) : nullptr;
			if (e == nullptr || !EstObjet(*e) || !objets[i].GetFloat32("x", e->centre.x) || !objets[i].GetFloat32("y", e->centre.y) ||
				!objets[i].GetFloat32("z", e->centre.z)) return Refuser(chemin, "un objet est illisible");
		}
		for (usize i = 0; i < allumes.Size(); ++i) {
			Element *e = allumes[i].GetString("nom", nom) ? Chercher(copie, nom) : nullptr;
			if (e == nullptr || (e->type != "tele" && e->type != "climatiseur")) return Refuser(chemin, "un appareil est illisible");
			e->type += "_allume";
		}
		// La télécommande des climatiseurs : debout sur son support, couchée partout ailleurs.
		Element *blanche = Chercher(copie, "telecommande_clim"), *support = Chercher(copie, "support_clim");
		if (blanche != nullptr && support != nullptr) {
			const bool accrochee = blanche->centre.Distance(support->centre) < 0.001f;
			support->type = accrochee ? "support" : "support_vide";
			if (accrochee != (blanche->taille.y > blanche->taille.z)) {
				const float32 hauteur = blanche->taille.y;
				blanche->taille.y = blanche->taille.z;
				blanche->taille.z = hauteur;
			}
		}
		// La salle obtenue doit être celle qui a été enregistrée. Sinon un chiffre a changé dans le fichier, un objet y
		// manque, ou data/salle.txt n'est plus le même.
		if (Empreinte(copie) != empreinte) return Refuser(chemin, "il est abime ou fait pour une autre salle");
		salle = copie;
		return true;
	}

} // namespace piece
