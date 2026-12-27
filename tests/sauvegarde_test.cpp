// Test de la sauvegarde sur la vraie salle (data/salle.txt). Se lance depuis la racine du dépôt :
//   .\Build\Bin\Release-Windows\TestSauvegarde\TestSauvegarde.exe
// Il écrit dans logs/, qui n'est pas dans le dépôt, et n'y touche pas à la sauvegarde du joueur.
#include <cstdio>

#include "NKFileSystem/NkFile.h"
#include "NKLogger/NkLog.h"
#include "piece/sauvegarde.h"

using namespace nkentseu;

namespace {
	const char *const kFichier = "logs/essai_sauvegarde.json";
	int32 echecs = 0;
	void Verifie(bool ok, const char *nom) {
		std::printf("%s : %s\n", ok ? "OK   " : "ECHEC", nom);
		if (!ok) ++echecs;
	}
	piece::Element &Prendre(NkVector<piece::Element> &salle, const char *nom) {
		for (usize i = 0; i < salle.Size(); ++i)
			if (salle[i].nom == nom) return salle[i];
		return salle[0];
	}
	// Vrai si ce texte est refusé et si la salle est restée comme avant.
	bool Refuse(const NkString &texte, NkVector<piece::Element> &salle) {
		NkFile::WriteAllText(kFichier, texte.CStr());
		const uint32 avant = piece::Empreinte(salle);
		return !piece::Recharger(kFichier, salle) && piece::Empreinte(salle) == avant;
	}
	// Remplace le premier a trouvé.
	NkString Remplacer(const NkString &texte, const char *a, const char *b) {
		NkString t = texte;
		t.Replace(t.Find(a), NkString(a).Size(), b);
		return t;
	}
}

int main() {
	NkVector<piece::Element> depart;
	if (!piece::Charger("data/salle.txt", depart)) return 1;

	// Une ouverture faite à moitié : 2 manettes déplacées, 1 télé et 1 climatiseur allumés, la télécommande blanche au sol.
	NkVector<piece::Element> faite = depart;
	Prendre(faite, "manette1").centre = { -3.4217f, 0.463f, -3.7713f };
	Prendre(faite, "manette3").centre = { -5.2801f, 0.463f, -3.6304f };
	Prendre(faite, "tele1").type = "tele_allume";
	Prendre(faite, "clim_hall").type = "climatiseur_allume";
	piece::Element &blanche = Prendre(faite, "telecommande_clim");
	blanche.taille = { blanche.taille.x, blanche.taille.z, blanche.taille.y };
	blanche.centre = { -4.f, 0.0125f, 1.f };
	Prendre(faite, "support_clim").type = "support_vide";

	Verifie(piece::Enregistrer(kFichier, faite), "la salle s'enregistre");
	NkVector<piece::Element> relue = depart;
	Verifie(piece::Recharger(kFichier, relue), "elle se recharge");
	float32 ecart = 0.f;
	bool types = relue.Size() == faite.Size();
	for (usize i = 0; types && i < relue.Size(); ++i) {
		ecart = math::NkMax(ecart, math::NkMax(relue[i].centre.Distance(faite[i].centre), relue[i].taille.Distance(faite[i].taille)));
		types = relue[i].type == faite[i].type;
	}
	std::printf("ecart le plus grand apres rechargement : %.3e m\n", ecart);
	Verifie(types && ecart == 0.f, "tout est a la meme place, dans le meme etat");
	Verifie(piece::Enregistrer(kFichier, depart) && piece::Recharger(kFichier, relue) && piece::Empreinte(relue) == piece::Empreinte(depart) &&
				Prendre(relue, "support_clim").type == "support" && Prendre(relue, "tele1").type == "tele",
			"une seconde sauvegarde remplace la premiere, et eteint et raccroche");

	// Ce qui doit être refusé.
	piece::Enregistrer(kFichier, faite);
	const NkString bon = NkFile::ReadAllText(kFichier);
	NkVector<piece::Element> salle = depart;
	Verifie(!piece::Recharger("logs/absent.json", salle), "fichier absent : refuse");
	Verifie(Refuse("", salle), "fichier vide : refuse");
	Verifie(Refuse(Remplacer(bon, "\"version\": 1", "\"version\": 2"), salle), "autre version : refuse");
	Verifie(Refuse(Remplacer(bon, "manette3", "manette9"), salle), "objet inconnu : refuse");
	Verifie(Refuse(Remplacer(bon, "manette3", "manette1"), salle), "un objet deux fois, un autre absent : refuse");
	Verifie(Refuse(Remplacer(bon, "tele1", "comptoir"), salle), "un meuble allume : refuse");
	NkVector<piece::Element> autre = depart;
	Prendre(autre, "etagere1").centre.x += 0.01f;
	Verifie(Refuse(bon, autre), "une etagere deplacee de 1 cm dans data/salle.txt : refuse");

	// Le fichier coupé après chacun de ses caractères, puis chaque caractère remplacé par un 7.
	logger.SetLevel(NkLogLevel::NK_ERROR); // sinon, des centaines de lignes de refus
	int32 coupes = 0, remplaces = 0, essais = 0;
	NkString fin = bon;
	fin.Trim();
	for (usize n = 1; n < fin.Size(); ++n)
		if (!Refuse(NkString(fin.CStr(), n), salle)) ++coupes;
	for (usize n = 0; n < fin.Size(); ++n) {
		if (fin[n] == '7' || fin[n] == ' ' || fin[n] == '\n') continue;
		NkString t = fin;
		t[n] = '7';
		++essais;
		NkVector<piece::Element> s = depart;
		NkFile::WriteAllText(kFichier, t.CStr());
		if (!piece::Recharger(kFichier, s)) continue;
		// Accepté : c'est bon seulement si la salle est la bonne, à 0.1 mm près.
		for (usize i = 0; i < s.Size(); ++i)
			if (s[i].type != faite[i].type || s[i].centre.Distance(faite[i].centre) > 0.0001f) { ++remplaces; break; }
	}
	std::printf("coupe a chacun de ses %d caracteres : %d mauvaises salles acceptees\n", (int)fin.Size() - 1, (int)coupes);
	std::printf("un caractere remplace par un 7, %d essais : %d mauvaises salles acceptees\n", (int)essais, (int)remplaces);
	Verifie(coupes == 0 && remplaces == 0, "un fichier abime ne donne jamais une mauvaise salle");
	NkFile::Delete(kFichier);
	std::printf("%d echec(s)\n", echecs);
	return echecs == 0 ? 0 : 1;
}
