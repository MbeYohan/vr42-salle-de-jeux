// Test du déplacement sur la vraie salle (data/salle.txt). Se lance depuis la racine du dépôt :
//   .\\Build\\Bin\\Release-Windows\\TestDeplacement\\TestDeplacement.exe
// Deux fois : la salle vide, puis avec les joueurs assis de data/joueurs.txt.
// 1. Il remplit la salle depuis l'entrée, de proche en proche : ce qui est rempli est ce qu'un joueur peut atteindre.
// 2. Il pousse le joueur dans tous les sens, avec des petits et des très longs pas : il ne doit jamais sortir du rempli.
#include <cstdio>

#include "interaction/deplacement.h"

using namespace nkentseu;
using math::NkVec3f;

namespace {

	constexpr float32 kCase = 0.025f;           // des cases de 2.5 cm
	constexpr int32 kNx = 600, kNz = 440;       // 15 x 11 m
	constexpr float32 kX0 = -14.f, kZ0 = -4.5f; // le coin de la grille, hors de la salle
	const NkVec3f kDepart = { -4.27f, 1.7f, 2.9f };
	int32 echecs = 0;

	void Verifie(bool ok, const char *nom) {
		std::printf("%s : %s\n", ok ? "OK   " : "ECHEC", nom);
		if (!ok) ++echecs;
	}

	int32 Case(const NkVec3f &p) {
		const int32 i = (int32)((p.x - kX0) / kCase + 0.5f), k = (int32)((p.z - kZ0) / kCase + 0.5f);
		return i < 0 || i >= kNx || k < 0 || k >= kNz ? -1 : k * kNx + i;
	}
	NkVec3f Centre(int32 c) { return { kX0 + (float32)(c % kNx) * kCase, 1.7f, kZ0 + (float32)(c / kNx) * kCase }; }

	// Vrai si le joueur est dans une case atteinte, ou à une case près (il s'arrête entre deux centres).
	bool Atteint(const NkVector<uint8> &rempli, const NkVec3f &p) {
		for (int32 dx = -1; dx <= 1; ++dx)
			for (int32 dz = -1; dz <= 1; ++dz) {
				const int32 c = Case({ p.x + (float32)dx * kCase, p.y, p.z + (float32)dz * kCase });
				if (c >= 0 && rempli[c]) return true;
			}
		return false;
	}

	struct Lieu { const char *nom; float32 x, z; bool attendu; };

	void Essayer(const char *titre, const NkVector<piece::Element> &salle, const NkVector<Lieu> &lieux) {
		std::printf("--- %s\n", titre);
		const NkVector<piece::Obstacle> obstacles = piece::Obstacles(salle);
		std::printf("%d elements, %d obstacles\n", (int)salle.Size(), (int)obstacles.Size());
		Verifie(interaction::PositionLibre(obstacles, kDepart), "le depart est libre");

		NkVector<uint8> rempli;
		for (int32 i = 0; i < kNx * kNz; ++i) rempli.PushBack(0);
		NkVector<int32> atteintes; // les cases remplies, dans l'ordre où on les trouve
		atteintes.PushBack(Case(kDepart));
		rempli[Case(kDepart)] = 1;
		bool auBord = false;
		for (usize i = 0; i < atteintes.Size(); ++i) {
			const int32 c = atteintes[i], x = c % kNx, z = c / kNx;
			if (x == 0 || x == kNx - 1 || z == 0 || z == kNz - 1) { auBord = true; continue; }
			const int32 voisines[4] = { c - 1, c + 1, c - kNx, c + kNx };
			for (int32 v : voisines)
				if (!rempli[v] && interaction::PositionLibre(obstacles, Centre(v))) {
					rempli[v] = 1;
					atteintes.PushBack(v);
				}
		}
		std::printf("surface ou le centre du joueur peut aller : %.2f m2\n", (double)atteintes.Size() * kCase * kCase);
		Verifie(!auBord, "on ne sort pas du batiment");

		for (const Lieu &l : lieux) {
			const int32 c = Case({ l.x, 1.7f, l.z });
			char nom[96];
			std::snprintf(nom, sizeof nom, "%s : %s", l.nom, l.attendu ? "on y arrive" : "on n'y va pas");
			Verifie((rempli[c] != 0) == l.attendu, nom);
		}

		// Une image normale (2.5 m/s a 144 Hz), une image lente, et le pire du simulateur : 7.5 m/s avec Maj pendant 0.25 s.
		const float32 longueurs[3] = { 0.017f, 0.30f, 1.875f };
		uint32 pousses = 0, sortis = 0, sautes = 0;
		for (usize i = 0; i < atteintes.Size(); i += 61)
			for (int32 a = 0; a < 24; ++a)
				for (float32 l : longueurs) {
					const float32 angle = (float32)a * 3.14159265f / 12.f;
					const NkVec3f pas = { l * math::NkCos(angle), 0.f, l * math::NkSin(angle) }, d = Centre(atteintes[i]);
					if (!Atteint(rempli, interaction::Avancer(obstacles, d, pas))) ++sortis;
					// Le même pas sans découpe : seule l'arrivée est testée.
					const NkVec3f arrivee = d + pas;
					if (interaction::PositionLibre(obstacles, arrivee) && !Atteint(rempli, arrivee)) ++sautes;
					++pousses;
				}
		std::printf("%u deplacements essayes ; sans decoupe, %u finiraient la ou l'on ne peut pas aller\n", pousses, sautes);
		Verifie(sortis == 0, "aucun deplacement ne traverse un obstacle");
	}

} // namespace

int main() {
	NkVector<piece::Element> salle;
	if (!piece::Charger("data/salle.txt", salle)) return 1;
	const NkVector<Lieu> lieux = {
		{ "derriere le comptoir", -1.20f, 0.25f, true },
		{ "devant l'etagere de la tele 1", -3.54f, -3.25f, true },
		{ "devant l'etagere de la tele 2", -5.40f, -3.25f, true },
		{ "devant l'etagere de la tele 3", -2.72f, -0.67f, true },
		{ "devant les casques du couloir", -7.90f, -0.30f, true },
		{ "petite salle", -7.80f, -2.40f, true },
		{ "devant les simulateurs de conduite", -11.00f, 2.80f, true },
		{ "salle du fond", -11.90f, -1.00f, true },
		{ "dans le comptoir", -1.44f, 0.76f, false },
		{ "dans un fauteuil", -3.72f, -2.70f, false },
		{ "dehors, derriere la porte d'entree", -4.27f, 4.00f, false },
		{ "derriere la porte scellee", -9.77f, -1.40f, false },
	};
	Essayer("la salle vide", salle, lieux);

	// Les clients assis pendant l'étude : ils bloquent, mais la tâche reste faisable.
	if (!piece::Charger("data/joueurs.txt", salle)) return 1;
	const NkVector<Lieu> avecJoueurs = {
		{ "derriere le comptoir, devant le tiroir", -1.95f, 0.25f, true },
		{ "devant l'etagere de la tele 1", -3.42f, -3.25f, true },
		{ "devant l'etagere de la tele 2", -5.28f, -3.25f, true },
		{ "devant les casques du couloir", -7.90f, -0.30f, true },
		{ "devant les simulateurs de conduite", -11.00f, 2.80f, true },
		{ "sur un joueur du poste 3", -3.09f, -0.625f, false },
		{ "entre les joueurs et la tele 3", -2.72f, -0.67f, false },
		{ "sur les pieds d'un client du hall", -6.375f, 0.95f, false },
	};
	Essayer("avec les joueurs assis", salle, avecJoueurs);
	std::printf("%d echec(s)\n", echecs);
	return echecs == 0 ? 0 : 1;
}
