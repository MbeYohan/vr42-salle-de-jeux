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

	Verifie(!Clic(s, -2.00f, 1.30f, Centre("manette3")), "devant le comptoir, la facade empeche de prendre une manette");
	Verifie(!Clic(s, -4.27f, 2.90f, Centre("manette1")), "depuis l'entree, c'est trop loin");

	// Le travail complet : chaque manette du tiroir à une place.
	const char *const manettes[4] = { "manette1", "manette2", "manette3", "manette4" };
	const char *const places[4] = { "place_tele1_fond", "place_tele1_devant", "place_tele2_fond", "place_tele2_devant" };
	for (int32 i = 0; i < 4; ++i) {
		const bool prise = Clic(s, -1.95f, 0.25f, Centre(manettes[i])) && salle[s.tenu].nom == manettes[i];
		const NkVec3f place = Centre(places[i]);
		const bool posee = prise && Clic(s, place.x, -3.25f, { place.x, 0.43f, place.z });
		std::printf("%s : ecart %.3e m\n", manettes[i], interaction::EcartPlace(salle, *piece::Trouver(salle, manettes[i])));
		Verifie(posee && interaction::CompterPlaces(salle, s) == i + 1, "prise dans le tiroir et posee a sa place");
	}

	// Ce qui doit être refusé ou jugé faux.
	const NkVec3f place = Centre("place_tele1_devant");
	Verifie(Clic(s, place.x, -3.25f, Centre("manette2")) && interaction::CompterPlaces(salle, s) == 3, "reprise : il en reste 3 en place");
	Verifie(!Clic(s, -5.18f, -3.25f, { -5.18f, 0.43f, -3.70f }) && s.tenu >= 0, "a cheval sur une manette deja posee : refusee");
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
	Verifie(m.vise < 0, "main passee a travers un mur : rien a prendre");
	test = garde;

	// La télécommande. La tête et la main sont dans la salle PlayStation, la main montre une télé ou un mur.
	interaction::Saisie r;
	Verifie(Clic(r, -2.15f, 1.35f, Centre("telecommande_tele")) && salle[r.tenu].nom == "telecommande_tele", "telecommande des teles prise sur le comptoir");
	const NkVec3f tete = { -4.27f, 1.7f, -2.0f }, mainT = { -4.27f, 1.45f, -2.4f };
	const auto montrer = [&](const NkVec3f &cible, const interaction::Saisie &qui) {
		const NkVec3f d = cible - mainT;
		return interaction::Telecommander(solides, salle, tete, mainT, d * (1.f / d.Len()), qui);
	};
	const piece::Element *vue = montrer(Centre("tele2"), r);
	Verifie(vue != nullptr && vue->nom == "tele2" && vue->type == "tele_allume", "la tele 2 s'allume");
	Verifie(piece::Trouver(salle, "tele1")->type == "tele", "la tele 1 reste eteinte");
	Verifie(montrer({ -4.45f, 1.27f, -3.85f }, r) == nullptr, "entre les deux teles : rien");
	const piece::Element *autre = montrer(Centre("tele8"), r);
	std::printf("en visant la tele 8 du couloir : %s\n", autre != nullptr ? autre->nom.CStr() : "rien");
	// Depuis la petite salle, tout droit vers le dos de la télé 8, accrochée de l'autre côté du mur.
	int32 traverses = 0;
	for (int32 i = 0; i < 200; ++i) {
		const NkVec3f la = { -7.79f + 0.001f * (float32)i, 1.45f, -2.4f };
		const piece::Element *t8 = interaction::Telecommander(solides, salle, { la.x, 1.7f, -2.6f }, la, { 0.f, -0.1f, 0.995f }, r);
		if (t8 != nullptr && t8->nom == "tele8") ++traverses;
	}
	std::printf("tele 8 allumee a travers le mur : %d fois sur 200\n", (int)traverses);
	Verifie(traverses == 0, "une tele derriere un mur : rien");
	Verifie(montrer(Centre("tele1"), interaction::Saisie()) == nullptr, "sans la telecommande en main : rien");
	const auto depuis = [&](const NkVec3f &oeil, const NkVec3f &cible, const interaction::Saisie &qui) {
		const NkVec3f vers = cible - oeil, d = vers * (1.f / vers.Len());
		return interaction::Telecommander(solides, salle, oeil, oeil + d * 0.4f, d, qui);
	};
	const NkVec3f simus = { -10.8f, 1.7f, 3.2f }, hall = { -4.27f, 1.7f, 2.0f };
	Verifie(depuis(simus, Centre("tele10"), r) == nullptr && depuis(simus, Centre("tele11"), r) == nullptr, "ecrans de conduite : ils ont leur telecommande");
	Verifie(depuis(simus, Centre("tele9"), r) != nullptr, "la tele 9, a cote d'eux, s'allume");
	Verifie(depuis(hall, Centre("clim_hall"), r) == nullptr, "la telecommande des teles ne fait rien aux climatiseurs");

	// La télécommande des climatiseurs, au mur, prise debout dans le passage de 49 cm. Bras tendu, la main passerait
	// à travers le mur : elle recule.
	interaction::Saisie c;
	const NkVec3f debout = { -0.99f, 1.7f, 0.25f }, murClim = Centre("telecommande_clim");
	Verifie(interaction::PositionLibre(obstacles, debout), "place libre devant la telecommande des climatiseurs");
	const NkVec3f versMur = murClim - debout;
	interaction::Viser(solides, salle, debout, debout + versMur * (0.47f / versMur.Len()), versMur * (1.f / versMur.Len()), c);
	Verifie(interaction::Cliquer(salle, c) && salle[c.tenu].nom == "telecommande_clim" && salle[c.tenu].taille.z > 0.16f, "elle est prise au mur, et couchee dans la main");
	const piece::Element *clim = depuis(hall, Centre("clim_hall"), c);
	Verifie(clim != nullptr && piece::EstAllume(*clim), "le climatiseur du hall se met en marche");
	Verifie(depuis(hall, Centre("tele1"), c) == nullptr, "elle ne fait rien aux teles");
	Verifie(depuis({ -6.8f, 1.7f, 1.3f }, Centre("clim_simu"), c) == nullptr, "climatiseur des simulateurs vise a travers le mur au-dessus de l'arche : rien");
	Verifie(depuis(simus, Centre("clim_simu"), c) != nullptr, "le meme, depuis la salle des simulateurs : en marche");
	std::printf("%d echec(s)\n", echecs);
	return echecs == 0 ? 0 : 1;
}
