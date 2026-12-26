// Test de la saisie sur la vraie salle (data/salle.txt). Se lance depuis la racine du dépôt :
//   .\\Build\\Bin\\Release-Windows\\TestSaisie\\TestSaisie.exe
// Le joueur est placé à un endroit, sa main vise un point : on vérifie ce qu'il prend et où il pose.
#include <cstdio>

#include "interaction/deplacement.h"
#include "interaction/saisie.h"

using namespace nkentseu;
using math::NkVec3f;

namespace {

	int32 echecs = 0;
	NkVector<piece::Element> salle, solides;
	NkVector<piece::Obstacle> obstacles;

	void Verifie(bool ok, const char *nom) {
		std::printf("%s : %s\n", ok ? "OK   " : "ECHEC", nom);
		if (!ok) ++echecs;
	}

	// Clique en visant un point depuis une place au sol. La main est 40 cm devant la tête et 25 cm plus bas.
	bool Clic(interaction::Saisie &s, float32 x, float32 z, const NkVec3f &cible) {
		const NkVec3f tete = { x, 1.7f, z };
		if (!interaction::PositionLibre(obstacles, tete)) std::printf("ECHEC : place interdite (%.2f, %.2f)\n", x, z), ++echecs;
		const NkVec3f vers = cible - tete;
		const float32 l = math::NkSqrt(vers.x * vers.x + vers.z * vers.z), devant = 0.07f; // penché de 50 degrés, voir le simulateur
		const NkVec3f main = { x + vers.x / l * devant, 1.7f - 0.47f, z + vers.z / l * devant }, d = cible - main;
		interaction::Viser(solides, salle, tete, main, d * (1.f / d.Len()), s);
		return interaction::Cliquer(salle, s);
	}
	NkVec3f Centre(const char *nom) { return piece::Trouver(salle, nom)->centre; }

} // namespace

int main() {
	if (!piece::Charger("data/salle.txt", salle)) return 1;
	solides = piece::Solides(salle);
	obstacles = piece::Obstacles(salle);
	interaction::Saisie s;
	Verifie(interaction::CompterPlaces(salle, s) == 0, "au depart, aucune manette en place");

	Verifie(!Clic(s, -1.25f, 1.30f, Centre("manette3")), "devant le comptoir, la facade empeche de prendre une manette");
	Verifie(!Clic(s, -4.27f, 2.90f, Centre("manette1")), "depuis l'entree, c'est trop loin");

	// Le travail complet : chaque manette du tiroir à une place.
	const char *const manettes[4] = { "manette1", "manette2", "manette3", "manette4" };
	const char *const places[4] = { "place_tele1_fond", "place_tele1_devant", "place_tele2_fond", "place_tele2_devant" };
	for (int32 i = 0; i < 4; ++i) {
		const bool prise = Clic(s, -1.25f, 0.25f, Centre(manettes[i])) && salle[s.tenue].nom == manettes[i];
		const NkVec3f place = Centre(places[i]);
		const bool posee = prise && Clic(s, place.x, -3.25f, { place.x, 0.43f, place.z });
		std::printf("%s : ecart %.3e m\n", manettes[i], interaction::EcartPlace(salle, *piece::Trouver(salle, manettes[i])));
		Verifie(posee && interaction::CompterPlaces(salle, s) == i + 1, "prise dans le tiroir et posee a sa place");
	}

	// Ce qui doit être refusé ou jugé faux.
	const NkVec3f place = Centre("place_tele1_devant");
	Verifie(Clic(s, place.x, -3.25f, Centre("manette2")) && interaction::CompterPlaces(salle, s) == 3, "reprise : il en reste 3 en place");
	Verifie(!Clic(s, -5.18f, -3.25f, { -5.18f, 0.43f, -3.70f }) && s.tenue >= 0, "a cheval sur une manette deja posee : refusee");
	Verifie(Clic(s, -3.71f, -3.25f, { -3.71f, 0.60f, -3.57f }) && interaction::CompterPlaces(salle, s) == 3, "devant la console : posee, pas comptee");
	Verifie(Clic(s, -3.71f, -3.25f, Centre("manette2")), "reprise devant la console");
	Verifie(Clic(s, place.x, -3.25f, { place.x + 0.06f, 0.43f, place.z }) && interaction::CompterPlaces(salle, s) == 3, "a 6 cm de sa place : pas comptee");
	Clic(s, place.x, -3.25f, Centre("manette2"));
	Verifie(Clic(s, place.x, -3.25f, { place.x + 0.04f, 0.43f, place.z }) && interaction::CompterPlaces(salle, s) == 4, "a 4 cm de sa place : comptee");
	Clic(s, place.x, -3.25f, Centre("manette2"));
	Verifie(Clic(s, -4.27f, 1.00f, { -4.27f, 0.f, 0.30f }) && math::NkFabs(Centre("manette2").y - 0.033f) < 0.001f, "lachee au sol : elle repose dessus");

	// La main de l'autre côté d'un mur : la tête à 20 cm du mur du comptoir, la main à 40 cm.
	interaction::Saisie m;
	piece::Element &test = salle[0];
	const piece::Element garde = test;
	test = { "manette", "essai", { -2.50f, 1.40f, -0.50f }, { 0.16f, 0.066f, 0.106f } };
	interaction::Viser(solides, salle, { -2.50f, 1.7f, 0.21f }, { -2.50f, 1.45f, -0.19f }, { 0.f, 0.f, -1.f }, m);
	Verifie(m.visee < 0, "main passee a travers un mur : rien a prendre");
	test = garde;
	std::printf("%d echec(s)\n", echecs);
	return echecs == 0 ? 0 : 1;
}
