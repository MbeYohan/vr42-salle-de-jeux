// Test du mode étude sur la vraie salle (data/salle.txt). Se lance depuis la racine du dépôt :
//   .\Build\Bin\Release-Windows\TestEtude\TestEtude.exe
// Il écrit dans logs/, jamais dans etude/.
#include <cstdio>

#include "NKFileSystem/NkFile.h"
#include "etude/etude.h"
#include "interaction/deplacement.h"

using namespace nkentseu;
using math::NkVec3f;

namespace {
	const char *const kFichier = "logs/essai_etude.csv";
	int32 echecs = 0;
	void Verifie(bool ok, const char *nom) {
		std::printf("%s : %s\n", ok ? "OK   " : "ECHEC", nom);
		if (!ok) ++echecs;
	}
	// Marche tout droit pendant n images de 10 ms, à 2.5 m/s, avec le vrai déplacement.
	void Marcher(etude::Essai &e, const NkVector<piece::Obstacle> &obstacles, NkVec3f &corps, const NkVec3f &sens, int32 n) {
		for (int32 i = 0; i < n; ++i) {
			const NkVec3f avant = corps, pas = sens * 0.025f;
			corps = interaction::Avancer(obstacles, corps, pas);
			etude::Suivre(e, 0.01, pas, corps - avant);
		}
	}
}

int main() {
	NkVector<piece::Element> salle;
	if (!piece::Charger("data/salle.txt", salle)) return 1;
	const NkVector<piece::Obstacle> obstacles = piece::Obstacles(salle);
	if (NkFile::Exists(kFichier)) NkFile::Delete(kFichier);
	const NkVec3f rien = { 0.f, 0.f, 0.f }, avant = { 0.f, 0.f, -1.f };

	etude::Essai e;
	Verifie(!etude::Preparer(kFichier, "Paul", "1", "continu", e), "un nom a la place du code : refuse");
	Verifie(!etude::Preparer(kFichier, "P1", "", "continu", e), "sans rang : refuse");
	Verifie(!etude::Preparer(kFichier, "P1", "1", "vite", e), "mode inconnu : refuse");
	Verifie(etude::Preparer(kFichier, "P1", "1", "continu", e), "P1, essai 1, continu : accepte");

	// Le chrono part au premier pas, puis compte aussi les arrêts.
	NkVec3f corps = { -4.27f, 1.7f, 2.9f };
	Marcher(e, obstacles, corps, rien, 100);
	Verifie(!e.commence && e.temps == 0.0, "1 s sans bouger : le chrono n'est pas parti");
	Marcher(e, obstacles, corps, avant, 100);
	Verifie(math::NkFabs(e.temps - 1.0) < 1e-9 && math::NkFabs(e.distance - 2.5f) < 0.001f && e.collisions == 0, "1 s de marche : 1.000 s, 2.50 m, 0 collision");
	Marcher(e, obstacles, corps, rien, 200);
	Verifie(math::NkFabs(e.temps - 3.0) < 1e-9 && math::NkFabs(e.distance - 2.5f) < 0.001f, "2 s d'arret : le temps continue, pas la distance");

	// Contre un mur : une collision par contact, pas une par image.
	NkVec3f mur = { -4.27f, 1.7f, 3.0f };
	etude::Essai c;
	Marcher(c, obstacles, mur, { 0.f, 0.f, 1.f }, 200);
	Verifie(c.collisions == 1, "2 s a pousser contre la porte : 1 collision");
	Marcher(c, obstacles, mur, avant, 20);
	Marcher(c, obstacles, mur, { 0.f, 0.f, 1.f }, 100);
	Verifie(c.collisions == 2, "reculer puis revenir : 2 collisions");
	Marcher(c, obstacles, mur, { -0.7f, 0.f, 0.7f }, 10);
	Verifie(c.collisions == 2, "glisser le long sans la quitter : toujours 2");

	// La fin : les 4 manettes sur une étagère, bien ou mal posées.
	interaction::Saisie s;
	const char *const places[4] = { "place_tele1_fond", "place_tele1_devant", "place_tele2_fond", "place_tele2_devant" };
	int32 posees = 0;
	usize derniere = 0;
	Verifie(!etude::ToutPose(salle, s), "manettes dans le tiroir : pas fini");
	for (usize i = 0; i < salle.Size(); ++i) {
		if (salle[i].type != "manette") continue;
		const NkVec3f place = piece::Trouver(salle, places[posees++])->centre;
		salle[i].centre = { place.x, 0.43f + salle[i].taille.y * 0.5f, place.z };
		derniere = i;
		if (posees == 3) Verifie(!etude::ToutPose(salle, s), "3 posees sur 4 : pas fini");
	}
	Verifie(etude::ToutPose(salle, s), "les 4 posees : fini");
	s.tenu = (int32)derniere;
	Verifie(!etude::ToutPose(salle, s), "la derniere encore dans la main, au-dessus de l'etagere : pas fini");
	s.tenu = -1;
	const NkVec3f bonne = salle[derniere].centre;
	salle[derniere].centre = { bonne.x, 0.033f, -3.f };
	Verifie(!etude::ToutPose(salle, s), "la derniere au sol : pas fini");
	salle[derniere].centre = { bonne.x, bonne.y, -3.52f };
	Verifie(etude::ToutPose(salle, s), "la derniere a cheval sur le bord de l'etagere : fini");
	salle[derniere].centre = { -2.32f, bonne.y, -0.67f };
	Verifie(etude::ToutPose(salle, s), "la derniere sous la tele 3 : fini, mais au mauvais poste");
	etude::Terminer(e, salle, false);
	Verifie(e.malPoses == 1 && !e.abandon, "elle compte comme mal posee");
	Marcher(e, obstacles, corps, avant, 100);
	Verifie(math::NkFabs(e.temps - 3.0) < 1e-9, "apres la fin, plus rien ne compte");

	// Le fichier.
	Verifie(etude::Ecrire(kFichier, e), "la ligne s'ecrit");
	const NkString attendu = "P1,1,continu,3.000,0,1,2.500,0,non,10.000,0,\n";
	Verifie(etude::Ligne(e) == attendu, "la ligne attendue");
	etude::Essai autre;
	Verifie(!etude::Preparer(kFichier, "P1", "1", "continu", autre), "le meme essai une seconde fois : refuse");
	Verifie(etude::Preparer(kFichier, "P1", "2", "continu", autre), "l'essai 2 de P1 : accepte");
	etude::Terminer(autre, salle, true);
	etude::Ecrire(kFichier, autre);
	std::printf("%s", NkFile::ReadAllText(kFichier).CStr());
	NkFile::Delete(kFichier);

	// La pièce d'entraînement : le départ doit y être libre.
	NkVector<piece::Element> vide;
	Verifie(piece::Charger("data/entrainement.txt", vide) && interaction::PositionLibre(piece::Obstacles(vide), { -4.27f, 1.7f, 2.9f }), "on peut demarrer dans la piece d'entrainement");
	std::printf("%d echec(s)\n", echecs);
	return echecs == 0 ? 0 : 1;
}
