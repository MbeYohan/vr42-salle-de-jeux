// Test du temps payé, sur les vrais postes (data/postes.txt). Se lance depuis la racine du dépôt :
//   .\Build\Bin\Release-Windows\TestTemps\TestTemps.exe
#include <cstdio>

#include "interface/temps.h"

using namespace nkentseu;

namespace {
	int32 echecs = 0;
	void Verifie(bool ok, const char *nom) {
		std::printf("%s : %s\n", ok ? "OK   " : "ECHEC", nom);
		if (!ok) ++echecs;
	}
	// Compte les bips d'un poste qui a 5 s, pendant 30 s, avec une image toutes les dt secondes.
	int32 Compter(float32 dt) {
		temps::Poste p;
		p.duree = 5.f;
		temps::Appuyer(p);
		int32 bips = 0;
		for (float32 t = 0.f; t < 30.f; t += dt)
			if (temps::Ecouler(p, dt)) ++bips;
		return bips;
	}
}

int main() {
	NkVector<piece::Element> salle;
	NkVector<temps::Poste> postes;
	if (!piece::Charger("data/salle.txt", salle)) return 1;
	const usize avant = salle.Size();
	Verifie(temps::Charger("data/postes.txt", salle, postes) && postes.Size() == 4, "4 postes lus");
	Verifie(salle.Size() == avant + 4, "un panneau par poste, ajoute a la salle");
	bool libre = true, plafond = true;
	for (usize i = 0; i < postes.Size(); ++i) {
		const piece::Element &a = salle[postes[i].affiche];
		if (a.centre.y + a.taille.y * 0.5f > 2.5f) plafond = false;
		for (usize k = 0; k < avant; ++k) { // le mur touche le dos du panneau, une cage le contient : on ne regarde que les teles
			const piece::Element &e = salle[k];
			if (!e.type.StartsWith("tele") && e.type != "ecran") continue;
			if (math::NkFabs(a.centre.x - e.centre.x) < (a.taille.x + e.taille.x) * 0.5f && math::NkFabs(a.centre.y - e.centre.y) < (a.taille.y + e.taille.y) * 0.5f &&
				math::NkFabs(a.centre.z - e.centre.z) < (a.taille.z + e.taille.z) * 0.5f) libre = false;
		}
	}
	Verifie(plafond, "aucun panneau ne traverse le plafond");
	Verifie(libre, "aucun panneau ne cache une tele");

	Verifie(temps::Ecrire(600.f) == "10:00" && temps::Ecrire(59.2f) == "01:00" && temps::Ecrire(9.f) == "00:09", "le temps s'ecrit en minutes et secondes");
	Verifie(temps::Ecrire(0.01f) == "00:01" && temps::Ecrire(0.f) == "Fini", "00:00 ne s'affiche jamais avant la fin");

	Verifie(postes[0].reste == 900.f && postes[3].reste == 600.f, "15 min sur une PlayStation, 10 min sur le simulateur");
	temps::Poste p;
	p.duree = p.reste = 5.f;
	temps::Ecouler(p, 3.f);
	Verifie(p.reste == 5.f && NkString(temps::TypeAffiche(p)) == "affiche", "sans clic, le chrono ne bouge pas");
	temps::Appuyer(p);
	temps::Ecouler(p, 3.f);
	Verifie(p.reste == 2.f && NkString(temps::TypeAffiche(p)) == "affiche_allume", "un clic : il descend");
	temps::Ecouler(p, 3.f);
	Verifie(NkString(temps::TypeAffiche(p)) == "affiche_finie", "au bout du temps : fini");
	temps::Appuyer(p);
	Verifie(!p.lance && p.reste == 5.f && !temps::Ecouler(p, 60.f), "un clic apres la fin : arrete, au temps paye, sans bip");

	Verifie(Compter(1.f / 144.f) == temps::kBips, "a 144 images par seconde : 10 bips");
	Verifie(Compter(1.f / 30.f) == temps::kBips, "a 30 images par seconde : 10 bips aussi");
	Verifie(Compter(3.f) < temps::kBips, "le programme bloque 3 s : les bips manques ne sont pas rattrapes d'un coup");
	std::printf("%d echec(s)\n", echecs);
	return echecs == 0 ? 0 : 1;
}
