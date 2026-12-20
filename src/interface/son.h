// Son place : de quel cote on entend une source, et de combien elle est masquee par un obstacle.
// C'est de la logique pure (aucun appel audio) : un module audio du moteur lit les gains calcules ici.
// Regles : l'auditeur a une position ET une orientation (avant et haut), mises a jour chaque image ;
// l'attenuation suit 1/d avec une distance minimale ; l'occlusion se mesure avec trois rayons.
#pragma once
#include <cmath>
#include <vector>

namespace vr42::interface {

struct V3 { double x = 0, y = 0, z = 0; };
inline V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V3 operator*(V3 a, double s) { return {a.x * s, a.y * s, a.z * s}; }
inline double Dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V3 Cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline double Longueur(V3 a) { return std::sqrt(Dot(a, a)); }
inline V3 Norme(V3 a) { const double n = Longueur(a); return n > 1e-9 ? a * (1.0 / n) : V3{}; }

// L'auditeur : la tete, pas le corps.
struct Auditeur {
    V3 position;                 // position de la tete (le decalage de monde de la locomotion y est deja ajoute)
    V3 avant{0, 0, -1};
    V3 haut{0, 1, 0};
};

struct Gains { double gauche = 0, droite = 0; };  // de 0 a 1

// Gains stereo : panoramique a puissance constante, attenuation 1/d (distance minimale distMin).
inline Gains GainsStereo(const Auditeur& a, V3 source, double distMin = 1.0) {
    const V3 vers = source - a.position;
    const double d = Longueur(vers);
    const double dEff = d < distMin ? distMin : d;
    const V3 droite = Norme(Cross(a.avant, a.haut));
    const double p = d > 1e-9 ? Dot(droite, vers * (1.0 / d)) : 0.0;  // -1 : a gauche, +1 : a droite
    const double theta = (p + 1.0) * 3.14159265358979 / 4.0;
    const double att = distMin / dEff;
    return {std::cos(theta) * att, std::sin(theta) * att};
}

// Un obstacle : une boite alignee sur les axes (les murs, meubles et joueurs assis que fournit src/piece).
struct Boite { V3 min, max; };

inline bool SegmentTraverse(const Boite& b, V3 a, V3 c) {
    double t0 = 0.0, t1 = 1.0;
    const double o[3] = {a.x, a.y, a.z}, dv[3] = {c.x - a.x, c.y - a.y, c.z - a.z};
    const double lo[3] = {b.min.x, b.min.y, b.min.z}, hi[3] = {b.max.x, b.max.y, b.max.z};
    for (int i = 0; i < 3; ++i) {
        if (std::fabs(dv[i]) < 1e-12) {
            if (o[i] < lo[i] || o[i] > hi[i]) return false;
        } else {
            double ta = (lo[i] - o[i]) / dv[i], tb = (hi[i] - o[i]) / dv[i];
            if (ta > tb) { const double t = ta; ta = tb; tb = t; }
            if (ta > t0) t0 = ta;
            if (tb < t1) t1 = tb;
            if (t0 > t1) return false;
        }
    }
    return true;
}

// Occlusion : trois rayons de la source vers l'oreille, decales de `ecart` le long de la droite de la tete.
// Renvoie la part de rayons bloques (0, 1/3, 2/3 ou 1). Un seul rayon ferait tout ou rien : le son sauterait.
inline double Occlusion(const Auditeur& a, V3 source, const std::vector<Boite>& obstacles, double ecart = 0.3) {
    const V3 droite = Norme(Cross(a.avant, a.haut));
    int bloques = 0;
    for (int k = -1; k <= 1; ++k) {
        const V3 cible = a.position + droite * (ecart * k);
        for (const Boite& b : obstacles)
            if (SegmentTraverse(b, source, cible)) { ++bloques; break; }
    }
    return bloques / 3.0;
}

// Volume final : gains stereo multiplies par (1 - occlusion).
inline Gains GainsFinals(const Auditeur& a, V3 source, const std::vector<Boite>& obstacles) {
    Gains g = GainsStereo(a, source);
    const double v = 1.0 - Occlusion(a, source, obstacles);
    return {g.gauche * v, g.droite * v};
}

}  // namespace vr42::interface
