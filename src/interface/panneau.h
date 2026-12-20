// Panneau lisible : calcule la taille d'un texte pour qu'on le lise a la distance ou il est regarde.
// On raisonne en ANGLE : une lettre lisible occupe environ un degre (distance / 57) pour un casque a
// 21 pixels par degre ; avec un autre ecran on garde le meme nombre de pixels par lettre.
#pragma once
#include <cmath>
#include <string>

namespace vr42::interface {

constexpr double kPi = 3.14159265358979;
constexpr double kPixelsParDegreReference = 21.0;  // casque de reference
constexpr double kPixelsLisible = 20.0;            // au moins 20 pixels de haut : on lit sans effort
constexpr double kPixelsPenible = 10.0;            // en dessous : illisible
constexpr double kDistanceMinM = 0.75, kDistanceMaxM = 3.0, kDistanceDefautM = 1.5;  // zone confortable
constexpr size_t kCaracteresMax = 100;

// Pixels par degre au centre de l'image : focale en pixels = (hauteur / 2) / tan(champ / 2).
inline double PixelsParDegre(int hauteurImagePx, double champVerticalDeg) {
    const double focale = (hauteurImagePx * 0.5) / std::tan(champVerticalDeg * 0.5 * kPi / 180.0);
    return focale * kPi / 180.0;
}

// Hauteur d'une lettre, en metres, pour qu'elle soit lisible a `distanceM`.
inline double HauteurLettreM(double distanceM, double pixelsParDegre) {
    if (pixelsParDegre <= 0.0) return 0.0;
    return distanceM / 57.0 * kPixelsParDegreReference / pixelsParDegre;
}

// Hauteur d'une lettre a l'ecran, en pixels, quand on la regarde de `distanceM`.
inline double PixelsDeLettre(double hauteurM, double distanceM, double pixelsParDegre) {
    if (distanceM <= 0.0) return 0.0;
    return std::atan(hauteurM / distanceM) * 180.0 / kPi * pixelsParDegre;
}

enum class Lisibilite { Illisible, Penible, Lisible };
inline Lisibilite Verdict(double pixels) {
    if (pixels >= kPixelsLisible) return Lisibilite::Lisible;
    if (pixels >= kPixelsPenible) return Lisibilite::Penible;
    return Lisibilite::Illisible;
}
inline const char* NomVerdict(Lisibilite v) {
    return v == Lisibilite::Lisible ? "LISIBLE" : (v == Lisibilite::Penible ? "PENIBLE" : "ILLISIBLE");
}

// Un panneau reste lisible s'il est dans la zone confortable (0,75 m a 3 m) et s'il n'est pas trop dense.
inline bool TexteAcceptable(const std::string& texte) { return !texte.empty() && texte.size() <= kCaracteresMax; }
inline double DistanceConfortable(double distanceM) {
    if (distanceM < kDistanceMinM) return kDistanceMinM;
    if (distanceM > kDistanceMaxM) return kDistanceMaxM;
    return distanceM;
}

// Un panneau pose dans la salle : ancre au MONDE (il reste fixe quand la personne bouge la tete).
struct Panneau {
    double x = 0.0, y = 1.6, z = 0.0;  // centre, en metres, dans le repere de la salle
    std::string texte;
    double hauteurLettreM = 0.0;
};

// Pose le panneau a `distanceM` devant un point de la salle (par exemple un poste), a hauteur des yeux.
inline Panneau PoserPanneau(double xPoste, double zPoste, const std::string& texte, double distanceM,
                            double pixelsParDegre) {
    Panneau p;
    const double d = DistanceConfortable(distanceM);
    p.x = xPoste;
    p.z = zPoste;  // la personne se tient a d du panneau, vers +Z
    p.texte = texte;
    p.hauteurLettreM = HauteurLettreM(d, pixelsParDegre);
    return p;
}

}  // namespace vr42::interface
