// Test de src/interface. Compile seul :
//   clang++ -std=c++17 -Wall -Wextra -I src tests/interface_test.cpp -o tests/interface_test && tests/interface_test
// Ne mesure rien : verifie le calcul sur des valeurs d'essai (data/salle_essai.txt), pas sur la salle reelle.
#include <cstdio>
#include "interface/panneau.h"
#include "interface/son.h"
using namespace vr42::interface;

static int echecs = 0;
static void Verifie(bool ok, const char* nom) { std::printf("%s : %s\n", ok ? "OK    " : "ECHEC ", nom); if (!ok) ++echecs; }

int main() {
    const double ppd = PixelsParDegre(720, 70.0);
    const double h = HauteurLettreM(0.75, ppd);
    Verifie(Verdict(PixelsDeLettre(h, 0.75, ppd)) == Lisibilite::Lisible, "lettre calculee pour 0,75 m : lisible a 0,75 m");
    Verifie(Verdict(PixelsDeLettre(h, 3.0, ppd)) == Lisibilite::Illisible, "meme lettre a 3 m : illisible");
    Verifie(Verdict(PixelsDeLettre(HauteurLettreM(3.0, ppd), 3.0, ppd)) == Lisibilite::Lisible, "lettre calculee pour 3 m : lisible a 3 m");
    Verifie(DistanceConfortable(0.2) == 0.75 && DistanceConfortable(9.0) == 3.0, "zone confortable bornee");
    Verifie(!TexteAcceptable(std::string(101, 'A')) && TexteAcceptable("POSTE 1"), "texte limite a 100 caracteres");
    const Panneau p = PoserPanneau(-2.0, -1.5, "POSTE 1", 1.5, ppd);
    Verifie(p.hauteurLettreM > 0.0 && p.x == -2.0, "panneau pose devant le poste, hauteur de lettre calculee");

    Auditeur a; a.position = {0, 1.6, 0};
    const V3 src = {1.5, 1.6, 0.0};  // a droite de l'auditeur (qui regarde -Z : sa droite est +X)
    Gains g = GainsStereo(a, src);
    Verifie(g.droite > g.gauche, "source a droite : plus fort dans l'oreille droite");
    a.avant = {0, 0, 1};  // l'auditeur se retourne : la source est maintenant a sa gauche
    g = GainsStereo(a, src);
    Verifie(g.gauche > g.droite, "apres un demi-tour : plus fort a gauche (orientation prise en compte)");
    const Boite mur{{0.7, 0, -1}, {0.8, 2.5, 1}};
    a = Auditeur{}; a.position = {0, 1.6, 0};
    Verifie(Occlusion(a, src, {mur}) == 1.0, "mur plein entre source et auditeur : occlusion 1");
    const V3 devant = {0.0, 1.6, -1.5};  // source devant l'auditeur ; les rayons visent ses deux oreilles et son centre
    const Boite petit{{0.1, 0, -1.0}, {1.0, 2.5, -0.5}};  // cache seulement le rayon de droite
    const double o = Occlusion(a, devant, {petit});
    Verifie(o > 0.3 && o < 0.4, "obstacle partiel : occlusion intermediaire (pas de tout ou rien)");
    Verifie(Occlusion(a, src, {}) == 0.0, "sans obstacle : occlusion 0");
    std::printf("%d echec(s)\n", echecs);
    return echecs == 0 ? 0 : 1;
}
