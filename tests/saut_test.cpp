// Test du saut et du chemin sur la vraie salle (data/salle.txt). Se lance depuis la racine du dépôt :
//   .\\Build\\Bin\\Release-Windows\\TestSaut\\TestSaut.exe
// Il écrit dans logs/, jamais dans etude/.
// 1. Le rayon de la main : où il touche le sol, et quand il ne le touche pas.
// 2. Le saut : sur une grille de points de la salle, vide puis avec les joueurs assis, un saut est fait exactement quand
//    PositionLibre dit oui, et il n'arrive jamais dans un obstacle. Un saut qui ne testerait que le déplacement le ferait.
// 3. Le chemin : la distance, les sauts, le fichier et les repères.
#include <cstdio>

#include "NKFileSystem/NkFile.h"
#include "interaction/chemin.h"
#include "interaction/deplacement.h"
#include "interaction/saut.h"

using namespace nkentseu;
using math::NkVec3f;

namespace {

	int32 echecs = 0;
	void Verifie(bool ok, const char *nom) {
		std::printf("%s : %s\n", ok ? "OK   " : "ECHEC", nom);
		if (!ok) ++echecs;
	}
	bool Proche(float32 a, float32 b) { return math::NkFabs(a - b) < 1e-4f; }

	const NkVec3f kDepart = { -4.27f, 1.7f, 2.9f }; // l'entrée de la salle, à hauteur d'yeux

	void Rayon() {
		std::printf("--- le rayon de la main\n");
		NkVec3f p = { 0.f, 0.f, 0.f };
		// 0.6 devant, 0.8 vers le bas : le sol est à 1.2 / 0.8 = 1.5 le long du rayon, donc 0.9 m devant la main.
		Verifie(interaction::VisserSol({ 0.f, 1.2f, 0.f }, { 0.6f, -0.8f, 0.f }, 0.f, p) && Proche(p.x, 0.9f) && Proche(p.y, 0.f) && Proche(p.z, 0.f),
				"main a 1.2 m, rayon vers le bas : le sol est touche a 0.9 m devant");
		Verifie(!interaction::VisserSol({ 0.f, 1.2f, 0.f }, { 1.f, 0.f, 0.f }, 0.f, p), "rayon horizontal : pas de sol");
		Verifie(!interaction::VisserSol({ 0.f, 1.2f, 0.f }, { 0.f, 1.f, 0.f }, 0.f, p), "rayon vers le haut : pas de sol");
		Verifie(!interaction::VisserSol({ 0.f, 1.2f, 0.f }, { 0.9992f, -0.04f, 0.f }, 0.f, p), "rayon presque horizontal : le sol est trop loin");
		Verifie(!interaction::VisserSol({ 0.f, -1.f, 0.f }, { 0.f, -1.f, 0.f }, 0.f, p), "main sous le sol : pas de sol");
	}

	// Sur une grille de points de la salle : un saut est fait exactement quand le point est libre et visible.
	void SautSurGrille(const char *titre, const NkVector<piece::Element> &salle) {
		std::printf("--- %s\n", titre);
		const NkVector<piece::Obstacle> obstacles = piece::Obstacles(salle);
		uint32 faits = 0, interdits = 0, caches = 0, fautes = 0, sansVue = 0;
		for (int32 i = -150; i <= 0; ++i) // x de -15 m à 0, tous les 10 cm
			for (int32 k = -50; k <= 60; ++k) { // z de -5 m à 6 m
				const NkVec3f cible = { (float32)i * 0.1f, 0.f, (float32)k * 0.1f };
				const NkVec3f ici = { cible.x, kDepart.y, cible.z };
				NkVec3f arrivee;
				const interaction::ResultatSaut r = interaction::Sauter(obstacles, kDepart, cible, arrivee);
				const bool libre = interaction::PositionLibre(obstacles, ici), vu = !interaction::ObstacleEntre(obstacles, kDepart, ici);
				if (r == interaction::ResultatSaut::Fait) {
					++faits;
					// Arrivé sur le point visé, à la hauteur de départ, sur une place libre et vue.
					if (!libre || !vu || !Proche(arrivee.x, cible.x) || !Proche(arrivee.z, cible.z) || !Proche(arrivee.y, kDepart.y)) ++fautes;
				} else {
					if (r == interaction::ResultatSaut::Interdit) ++interdits;
					else ++caches;
					// Un saut refusé laisse la personne où elle était, et ne refuse que ce qu'il faut refuser.
					if (!Proche(arrivee.x, kDepart.x) || !Proche(arrivee.z, kDepart.z)) ++fautes;
					if ((r == interaction::ResultatSaut::Interdit) == libre) ++fautes;
					if (r == interaction::ResultatSaut::Cache && vu) ++fautes;
				}
				if (libre && !vu) ++sansVue; // ce que PositionLibre seule aurait laissé faire
			}
		std::printf("%u points essayes : %u sauts faits, %u interdits (dans un obstacle), %u caches (derriere un obstacle)\n", faits + interdits + caches,
					faits, interdits, caches);
		std::printf("PositionLibre seule aurait laisse %u sauts de plus, a travers un mur ou un meuble, ou dehors\n", sansVue);
		Verifie(faits > 0 && interdits > 0 && caches > 0, "la grille contient des sauts faits, interdits et caches");
		Verifie(fautes == 0, "aucun saut n'arrive dans un obstacle ni derriere un obstacle ; un refus ne deplace personne");
		Verifie(sansVue == caches, "chaque saut cache est un point que PositionLibre seule aurait accepte");
	}

	void Lieu(const NkVector<piece::Obstacle> &obstacles, const char *nom, float32 dx, float32 dz, float32 x, float32 z,
			  interaction::ResultatSaut attendu) {
		NkVec3f arrivee;
		const NkVec3f depart = { dx, kDepart.y, dz };
		const bool bon = interaction::Sauter(obstacles, depart, { x, 0.f, z }, arrivee) == attendu;
		char texte[160];
		std::snprintf(texte, sizeof texte, "%s", nom);
		Verifie(bon, texte);
	}

	void Lieux(const NkVector<piece::Element> &salle, bool joueurs) {
		std::printf("--- des sauts connus%s\n", joueurs ? ", avec les joueurs" : "");
		const NkVector<piece::Obstacle> obstacles = piece::Obstacles(salle);
		using R = interaction::ResultatSaut;
		if (!joueurs) {
			Lieu(obstacles, "de l'entree vers le hall : on y saute", -4.27f, 2.9f, -4.27f, 1.5f, R::Fait);
			Lieu(obstacles, "de l'entree devant le comptoir : on y saute", -4.27f, 2.9f, -2.0f, 1.5f, R::Fait);
			Lieu(obstacles, "dans le comptoir : interdit", -4.27f, 2.9f, -1.44f, 0.76f, R::Interdit);
			Lieu(obstacles, "dans un fauteuil : interdit", -4.27f, 2.9f, -3.72f, -2.70f, R::Interdit);
			Lieu(obstacles, "dehors, derriere la porte d'entree : cache par le mur", -4.27f, 2.9f, -4.27f, 4.0f, R::Cache);
			Lieu(obstacles, "derriere la porte scellee : cache", -4.27f, 2.9f, -9.77f, -1.4f, R::Cache);
			Lieu(obstacles, "derriere le comptoir, depuis devant : le comptoir le cache", -2.0f, 1.5f, -1.2f, 0.25f, R::Cache);
		} else {
			Lieu(obstacles, "sur un joueur du poste 3 : interdit", -4.27f, 2.9f, -3.09f, -0.625f, R::Interdit);
			Lieu(obstacles, "sur les pieds d'un client du hall : interdit", -4.27f, 2.9f, -6.375f, 0.95f, R::Interdit);
		}
	}

	// Les murs sont sans epaisseur et se touchent par leurs bords : une visee pile sur la jointure de deux murs passait
	// entre les deux. Ici la ligne de (-10.3 ; 1.4) a (-10.6 ; -4.6) croit z = 0 en x = -10.37, ou mur_simu_4 finit
	// et ou mur_couloir_3 commence.
	void Jointure(const NkVector<piece::Element> &salle) {
		std::printf("--- une visee pile sur la jointure de deux murs\n");
		const NkVector<piece::Obstacle> obstacles = piece::Obstacles(salle);
		Verifie(interaction::ObstacleEntre(obstacles, { -10.3f, kDepart.y, 1.4f }, { -10.6f, kDepart.y, -4.6f }),
				"de (-10.3 ; 1.4) a (-10.6 ; -4.6), sur la jointure de deux murs : cache");
		Verifie(interaction::ObstacleEntre(obstacles, { -10.6f, kDepart.y, -4.6f }, { -10.3f, kDepart.y, 1.4f }),
				"la meme ligne dans l'autre sens : cache aussi");
		// La marge ne doit pas boucher un passage : la porte de l'entree reste franchissable en son milieu.
		Verifie(!interaction::ObstacleEntre(obstacles, { -4.275f, kDepart.y, 2.9f }, { -4.275f, kDepart.y, 1.5f }),
				"en dedans, sans mur entre les deux : pas cache");
	}

	void Chemins() {
		std::printf("--- le chemin\n");
		interaction::Chemin c;
		// 3 pas de 30 cm en x, un saut de 5 m, un pas de 40 cm : 1.0 m marche, un saut. La hauteur de la tete ne compte pas.
		interaction::Noter(c, 0.0, { 0.0f, 1.7f, 0.f }, false);
		interaction::Noter(c, 0.1, { 0.3f, 1.7f, 0.f }, false);
		interaction::Noter(c, 0.2, { 0.6f, 1.6f, 0.f }, false);
		interaction::Noter(c, 0.3, { 5.0f, 1.7f, 2.f }, true);
		interaction::Noter(c, 0.4, { 5.4f, 1.7f, 2.f }, false);
		Verifie(Proche(interaction::Distance(c), 1.0f), "distance marchee : 1.0 m, sans le saut ni la hauteur");
		Verifie(interaction::Sauts(c) == 1, "un saut compte");
		Verifie(interaction::Distance(interaction::Chemin{}) == 0.f && interaction::Sauts(interaction::Chemin{}) == 0, "un chemin vide : 0 m, 0 saut");

		const char *const fichier = "logs/chemin_test.csv";
		if (NkFile::Exists(fichier)) NkFile::Delete(fichier);
		Verifie(interaction::Ecrire(fichier, c), "le fichier s'ecrit");
		const NkString attendu = "temps_s,x_m,z_m,saut\n0.0000,0.0000,0.0000,0\n0.1000,0.3000,0.0000,0\n0.2000,0.6000,0.0000,0\n"
								 "0.3000,5.0000,2.0000,1\n0.4000,5.4000,2.0000,0\n";
		Verifie(NkFile::ReadAllText(fichier) == attendu, "le fichier contient le titre et un point par ligne");
		NkFile::Delete(fichier);

		// 3 m marches en pas de 1 cm : un repere tous les 15 cm, le premier compris.
		interaction::Chemin droit;
		for (int32 i = 0; i <= 300; ++i) interaction::Noter(droit, (float64)i * 0.01, { (float32)i * 0.01f, 1.7f, 0.f }, false);
		NkVector<piece::Element> reperes;
		interaction::Marques(droit, 0.f, reperes);
		std::printf("3 m marches : %llu reperes\n", (unsigned long long)reperes.Size());
		Verifie(reperes.Size() >= 19 && reperes.Size() <= 22, "un repere tous les 15 cm marches");
		Verifie(reperes[0].type == "pointeur" && Proche(reperes[0].centre.y, 0.003f), "un repere bleu pose sur le sol");

		interaction::Chemin saute;
		interaction::Noter(saute, 0.0, { 0.f, 1.7f, 0.f }, false);
		interaction::Noter(saute, 0.1, { 4.f, 1.7f, 0.f }, true);
		NkVector<piece::Element> arrivee;
		interaction::Marques(saute, 0.f, arrivee);
		Verifie(arrivee.Size() == 2 && arrivee[1].type == "pose_permise", "une arrivee de saut a son repere vert");

		// Un très long chemin : seuls les 300 derniers repères restent.
		interaction::Chemin long_;
		for (int32 i = 0; i <= 2000; ++i) interaction::Noter(long_, (float64)i * 0.01, { (float32)i * 0.2f, 1.7f, 0.f }, false);
		NkVector<piece::Element> derniers;
		interaction::Marques(long_, 0.f, derniers);
		Verifie((int32)derniers.Size() == interaction::kMarquesMax, "au plus 300 reperes, les plus recents");
	}

} // namespace

int main() {
	NkVector<piece::Element> salle;
	if (!piece::Charger("data/salle.txt", salle)) return 1;
	Rayon();
	SautSurGrille("la salle vide", salle);
	Lieux(salle, false);
	Jointure(salle);
	if (!piece::Charger("data/joueurs.txt", salle)) return 1;
	SautSurGrille("avec les joueurs assis", salle);
	Lieux(salle, true);
	Chemins();
	std::printf("%d echec(s)\n", echecs);
	return echecs == 0 ? 0 : 1;
}
