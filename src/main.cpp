// VR-42 : la tête et les deux yeux dans le simulateur NKXR.
// Point de départ : l'exemple MonProjetVR du kit R3D 1.1.0 (voir CREDITS.md).
//
// Chaque image :
//   1. NKXR : WaitFrame, BeginFrame, LocateViews (la pose et le champ de vision de chaque oeil) ;
//   2. NKRenderer : pour chaque oeil, la salle de data/salle.txt en 3D (src/piece/rendu.cpp), avec la
//      pose de l'oeil, montrée dans sa moitié de fenêtre, puis le panneau en 2D par-dessus ;
//   3. NKXR : EndFrame.
// À la fermeture, le journal donne le temps d'image : moyenne, médiane, centile 99, pire image, images lentes.
//
// Arguments (facultatifs) :
//   --ipd M      écart interpupillaire en mètres (défaut 0.063)
//   --images N   s'arrête seul après N images
//   --sans-prediction   dessine avec la pose de maintenant au lieu de la pose prédite
//   --metre      montre le mètre virtuel dès le départ (sinon, touche M)
//   --entrainement --mode saut   une minute dans une pièce vide, avant un essai de l'étude, dans le mode de cet essai
//   --etude P1 --essai 1 --mode continu   un essai de l'étude (continu ou saut), voir docs/PROTOCOLE.md
//   --joueurs    ajoute les clients assis de data/joueurs.txt, toujours là pendant un essai de l'étude
//   --pbr        calcule la lumière à chaque pixel au lieu de la lumière peinte (pour mesurer son coût)
// Variable utile : NK_XR_SIM_LATENCY_MS=20 fait rendre au simulateur une pose vieille de 20 ms.

#include "NKWindow/NKMain.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowConfig.h"
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkKeyboardEvent.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKLogger/NkLog.h"
#include "NKMath/NkFunctions.h"
#include "NKTime/NkChrono.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/Utilities/NkSort.h"

#include "NKRHI/Core/NkDeviceFactory.h"
#include "NKRenderer/NkRenderer.h"
#include "NKRenderer/Tools/Offscreen/NkOffscreenTarget.h"
#include "NKRenderer/Tools/Render2D/NkRender2D.h"
#include "NKRenderer/Tools/Text/NkTextRenderer.h"

#include "NKAudio/NkAudio.h"
#include "NKXR/NKXR.h"

#include "interaction/chemin.h"
#include "interaction/deplacement.h"
#include "interaction/saisie.h"
#include "interaction/saut.h"
#include "interface/temps.h"
#include "NKFileSystem/NkDirectory.h"
#include "NKFileSystem/NkFile.h"
#include "etude/etude.h"
#include "piece/piece.h"
#include "piece/rendu.h"
#include "piece/sauvegarde.h"

using namespace nkentseu;
using namespace nkentseu::renderer;
namespace nkxr = nkentseu::xr;

static void ConfigureAppData(NkAppData &d) { d.appName = "VR42"; }
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace {

	// La moitié de fenêtre d'un oeil, en pixels.
	struct Panneau {
		float32 x, y, l, h;
	};

	// Le plan proche : un point plus près de l'oeil que 5 cm n'est pas projeté.
	constexpr float32 kProche = 0.05f;

	// Un point du monde dans le repère de l'oeil. Convention OpenXR : l'oeil regarde vers -Z, Y vers le haut.
	NkVec3f VersOeil(const nkxr::NkXrView &vue, const NkVec3f &monde) {
		return vue.orientation.Conjugate() * (monde - vue.position);
	}

	// Projette un point du repère de l'oeil (devant lui : z <= -kProche) dans le panneau de cet oeil.
	NkVec2f Projeter(const nkxr::NkXrView &vue, const Panneau &p, const NkVec3f &local) {
		const float32 tx = local.x / -local.z;
		const float32 ty = local.y / -local.z;
		const float32 gauche = math::NkTan(vue.fov.angleLeft), droite = math::NkTan(vue.fov.angleRight);
		const float32 haut = math::NkTan(vue.fov.angleUp), bas = math::NkTan(vue.fov.angleDown);
		const float32 u = (tx - gauche) / (droite - gauche);
		const float32 v = (haut - ty) / (haut - bas);
		return { p.x + u * p.l, p.y + v * p.h };
	}

	// Garde la partie d'un segment d'écran qui tombe dans le panneau (Liang-Barsky) : une ligne ne
	// déborde pas chez l'autre oeil. Faux si rien n'est dans le panneau.
	bool CouperAuPanneau(const Panneau &p, NkVec2f &a, NkVec2f &b) {
		const float32 dx = b.x - a.x, dy = b.y - a.y;
		const float32 pk[4] = { -dx, dx, -dy, dy };
		const float32 qk[4] = { a.x - p.x, p.x + p.l - a.x, a.y - p.y, p.y + p.h - a.y };
		float32 t0 = 0.f, t1 = 1.f;
		for (int32 i = 0; i < 4; ++i) {
			if (pk[i] == 0.f) {
				if (qk[i] < 0.f) return false;
				continue;
			}
			const float32 t = qk[i] / pk[i];
			if (pk[i] < 0.f) { if (t > t1) return false; if (t > t0) t0 = t; }
			else { if (t < t0) return false; if (t < t1) t1 = t; }
		}
		const NkVec2f debut = { a.x + dx * t0, a.y + dy * t0 };
		b = { a.x + dx * t1, a.y + dy * t1 };
		a = debut;
		return true;
	}

	// Un segment du monde : la partie derrière le plan proche est coupée (sinon une ligne qui passe
	// sous les pieds disparaîtrait tout entière), puis le segment est tracé dans le panneau.
	void Segment(NkRender2D *r2d, const nkxr::NkXrView &vue, const Panneau &p, const NkVec3f &a, const NkVec3f &b,
				 const NkVec4f &couleur) {
		NkVec3f la = VersOeil(vue, a), lb = VersOeil(vue, b);
		const bool aDevant = la.z <= -kProche, bDevant = lb.z <= -kProche;
		if (!aDevant && !bDevant) return;
		if (!aDevant || !bDevant) {
			const float32 t = (-kProche - la.z) / (lb.z - la.z);
			const NkVec3f coupe = { la.x + (lb.x - la.x) * t, la.y + (lb.y - la.y) * t, -kProche };
			if (!aDevant) la = coupe; else lb = coupe;
		}
		NkVec2f ea = Projeter(vue, p, la), eb = Projeter(vue, p, lb);
		if (CouperAuPanneau(p, ea, eb)) r2d->DrawLine(ea, eb, couleur, 2.f);
	}

	// Où l'on se tient au départ : dans la porte d'entrée, face à la salle PlayStation. Le simulateur place la
	// tête en (0, 1.7, 0) : on ajoute ce décalage à sa première position.
	const char *const kArrangement = "data/arrangement.json"; // écrit par F5, relu par F9
	const char *const kEssais = "etude/essais.csv";
	const NkVec3f kDepart = { -4.27f, 0.f, 2.9f };

	// Les cotes du relevé (docs/PIECE.md) que le mètre virtuel vérifie et montre dans la salle.
	const piece::Cote kCotes[] = {
		{ "comptoir", "mur_fenetre", 'x', 0.54f },
		{ "mur_comptoir", "muret_arche", 'x', 3.03f },
		{ "mur_fenetre", "montant_simu_1", 'x', 8.98f },
		{ "tele1", "tele2", 'x', 0.91f },
		{ "poste1", "mur_tele3", 'x', 0.80f },
		{ "poste1", "poste3", 'z', 0.70f },
	};
	constexpr float32 kTolerance = 0.02f; // la scène doit être juste à 2 cm

	// Le panneau de consignes, ancré dans la salle : il reste à sa place quand la tête tourne.
	constexpr float32 kPanneauX = -4.27f, kPanneauY = 2.2f, kPanneauZ = 1.4f; // centre, en mètres : à 1.5 m du départ, au-dessus de la vue
	constexpr float32 kDistanceLecture = 1.5f; // la distance pour laquelle on choisit la taille des lettres
	constexpr float32 kPixelsVises = 24.f;     // le cours : une lettre se lit sans effort à partir de 20 pixels
	constexpr float32 kMarge = 0.03f;          // entre le texte et le bord du panneau, en mètres
	constexpr int32 kLignes = 2;
	constexpr float32 kLignePoste = 0.17f; // la taille de police d'un panneau de poste, en mètres
bool gSansCache = false; // S4 : --sans-cache => ancienne ecriture des lettres
	const char *const kConsignes[kLignes] = { "Prends un objet", "Pose-le a son poste" };

	// La taille du panneau dans la salle, en mètres, calculée une fois à partir du texte.
	struct TaillePanneau {
		float32 lettre;  // hauteur d'une majuscule
		float32 ligne;   // taille de police : hauteur d'une ligne, une majuscule en fait environ 70 %
		float32 largeur, hauteur;
	};

	float32 PixelsParRadian(const nkxr::NkXrView &vue, const Panneau &p) {
		return p.h / (math::NkTan(vue.fov.angleUp) - math::NkTan(vue.fov.angleDown));
	}

	// La largeur d'une lettre, en tailles de police (la police à la taille 100, divisée par 100).
	float32 LargeurLettre(NkTextRenderer *texte, char c) {
		const char lettre[2] = { c, 0 };
		return texte->CalcTextWidth(lettre, texte->GetDefaultFont(), 100.f) / 100.f;
	}

	// La lettre doit couvrir kPixelsVises à kDistanceLecture. La règle du cours (distance / 57, un degré)
	// ne donnerait que 10 pixels dans notre fenêtre : on part donc des pixels voulus.
	// Pour un petit angle : pixels = hauteur / distance * pixels par radian.
	// La largeur vient du texte, mesuré lettre par lettre comme il est écrit : il ne déborde pas du cadre.
	TaillePanneau CalculerPanneau(NkTextRenderer *texte, const nkxr::NkXrView &vue, const Panneau &p) {
		TaillePanneau t;
		t.lettre = kDistanceLecture * kPixelsVises / PixelsParRadian(vue, p);
		t.ligne = t.lettre / 0.7f;
		float32 plusLongue = 0.f;
		for (int32 i = 0; i < kLignes; ++i) {
			float32 l = 0.f;
			for (const char *c = kConsignes[i]; *c != 0; ++c) l += LargeurLettre(texte, *c);
			if (l > plusLongue) plusLongue = l;
		}
		t.largeur = plusLongue * t.ligne + 2.f * kMarge;
		t.hauteur = (float32)kLignes * t.ligne * 1.3f + 2.f * kMarge; // 1.3 : la ligne et l'espace qui la suit
		return t;
	}

	// Garde la partie d'un polygone convexe qui est du bon côté de la verticale x = limite
	// (gauche : on garde x <= limite). Chaque côté qui traverse la verticale y est coupé (Sutherland-Hodgman).
	// Rend le nombre de sommets gardés.
	int32 CouperVertical(const NkVec2f *entree, int32 n, NkVec2f *sortie, float32 limite, bool gauche) {
		int32 m = 0;
		for (int32 i = 0; i < n; ++i) {
			const NkVec2f a = entree[i], b = entree[(i + 1) % n];
			const bool aDedans = gauche ? a.x <= limite : a.x >= limite;
			const bool bDedans = gauche ? b.x <= limite : b.x >= limite;
			if (aDedans) sortie[m++] = a;
			if (aDedans != bDedans) {
				const float32 t = (limite - a.x) / (b.x - a.x);
				sortie[m++] = { limite, a.y + (b.y - a.y) * t };
			}
		}
		return m;
	}

	// Écrit une ligne lettre par lettre, chaque lettre à sa place dans la salle et à la taille de sa distance :
	// le texte suit la perspective du panneau. PushClip du kit ne découpe pas ce texte dans notre programme
	// (vu à l'écran) : une lettre qui sortirait de la moitié de fenêtre de cet oeil est sautée.
	void EcrireLigneAvant(NkTextRenderer *texte, const nkxr::NkXrView &vue, const Panneau &p, NkVec3f position,
					 const char *ligne, float32 hauteurLigne, const NkVec3f &droite = { 1.f, 0.f, 0.f }) {
		const NkFontHandle police = texte->GetDefaultFont();
		for (const char *c = ligne; *c != 0; ++c) {
			const NkVec3f local = VersOeil(vue, position);
			if (local.z <= -kProche) {
				const float32 taille = hauteurLigne / -local.z * PixelsParRadian(vue, p);
				const NkVec2f e = Projeter(vue, p, local);
				const char lettre[2] = { *c, 0 };
				if (e.x >= p.x && e.x + LargeurLettre(texte, *c) * taille <= p.x + p.l)
					texte->DrawText(e, lettre, police, taille, 0xFFFFFFFF);
			}
			position = position + droite * (LargeurLettre(texte, *c) * hauteurLigne);
		}
	}

// S4 : version optimisee. Memes pixels que EcrireLigneAvant, mais
//  - la largeur de chaque lettre est mise en cache (au lieu de 2 appels par lettre),
//  - PixelsParRadian (2 tan) est calcule une fois par ligne, pas une fois par lettre.
void EcrireLigne(NkTextRenderer *texte, const nkxr::NkXrView &vue, const Panneau &p, NkVec3f position, const char *ligne, float32 hauteurLigne,
				 const NkVec3f &droite = { 1.f, 0.f, 0.f }) {
	static float32 largeurs[256];
	static bool connue[256] = { false };
	const NkFontHandle police = texte->GetDefaultFont();
	const float32 pixelsParRadian = PixelsParRadian(vue, p);
	for (const char *c = ligne; *c != 0; ++c) {
		const unsigned char k = (unsigned char)*c;
		if (!connue[k]) { largeurs[k] = LargeurLettre(texte, *c); connue[k] = true; }
		const float32 l = largeurs[k];
		const NkVec3f local = VersOeil(vue, position);
		if (local.z <= -kProche) {
			const float32 taille = hauteurLigne / -local.z * pixelsParRadian;
			const NkVec2f e = Projeter(vue, p, local);
			const char lettre[2] = { *c, 0 };
			if (e.x >= p.x && e.x + l * taille <= p.x + p.l)
				texte->DrawText(e, lettre, police, taille, 0xFFFFFFFF);
		}
		position = position + droite * (l * hauteurLigne);
	}
}


	void DessinerPanneau(NkRender2D *r2d, NkTextRenderer *texte, const nkxr::NkXrView &vue, const Panneau &p,
						 const TaillePanneau &t, const NkVector<piece::Element> &solides) {
		const float32 mx = t.largeur * 0.5f, my = t.hauteur * 0.5f;
		// Ce panneau est peint par-dessus l'image. Sans ce test, on le verrait à travers les murs, et à l'envers de dos.
		if (vue.position.z <= kPanneauZ || !interaction::Visible(solides, vue.position, { kPanneauX, kPanneauY, kPanneauZ })) return;
		const NkVec3f coins[4] = { { kPanneauX - mx, kPanneauY + my, kPanneauZ }, { kPanneauX + mx, kPanneauY + my, kPanneauZ },
								   { kPanneauX + mx, kPanneauY - my, kPanneauZ }, { kPanneauX - mx, kPanneauY - my, kPanneauZ } };
		// Rien n'est dessiné si un coin passe derrière l'oeil : sa projection n'aurait plus de sens.
		NkVec2f ecran[4];
		for (int32 i = 0; i < 4; ++i) {
			const NkVec3f local = VersOeil(vue, coins[i]);
			if (local.z > -kProche) return;
			ecran[i] = Projeter(vue, p, local);
		}
		// Le fond : le quadrilatère projeté (un trapèze quand la tête tourne), coupé aux deux bords de cet oeil,
		// puis rempli en triangles qui partent tous du premier sommet.
		NkVec2f a[8], b[8];
		int32 n = CouperVertical(ecran, 4, a, p.x, false);
		n = CouperVertical(a, n, b, p.x + p.l, true);
		for (int32 i = 1; i + 1 < n; ++i) r2d->FillTriangle(b[0], b[i], b[i + 1], { 0.10f, 0.16f, 0.30f, 1.f });
		const NkVec4f bord = { 0.85f, 0.85f, 0.90f, 1.f };
		for (int32 i = 0; i < 4; ++i) Segment(r2d, vue, p, coins[i], coins[(i + 1) % 4], bord);

		// DrawText place le texte sur sa ligne de base (le bas des lettres sans jambage), pas sur son haut :
		// la première ligne de base est donc une hauteur de ligne sous le haut du texte.
		for (int32 i = 0; i < kLignes; ++i) {
			const float32 base = kPanneauY + my - kMarge - t.ligne * (1.f + 1.3f * (float32)i);
			(gSansCache ? EcrireLigneAvant : EcrireLigne)(texte, vue, p, { kPanneauX - mx + kMarge, base, kPanneauZ }, kConsignes[i], t.ligne, NkVec3f(1.f, 0.f, 0.f));
		}
	}

	// Le texte d'un panneau de poste : son nom et son temps payé, centrés. Le fond est un pavé de la salle. Le texte, lui,
	// est peint par-dessus l'image : il n'est écrit que si on est devant et si aucun mur ne cache un de ses deux bouts.
	void EcrirePoste(NkTextRenderer *texte, const nkxr::NkXrView &vue, const Panneau &p, const temps::Poste &poste,
					 const NkVector<piece::Element> &solides) {
		if ((vue.position - poste.centre).Dot(poste.avant) <= 0.f) return;
		const NkVec3f bout = poste.droite * (temps::kLargeur * 0.45f);
		if (!interaction::Visible(solides, vue.position, poste.centre - bout) ||
			!interaction::Visible(solides, vue.position, poste.centre + bout)) return;
		const NkString lignes[2] = { NkString("Poste ") + poste.nom, temps::Ecrire(poste.reste) };
		for (int32 i = 0; i < 2; ++i) {
			float32 largeur = 0.f;
			for (const char *c = lignes[i].CStr(); *c != 0; ++c) largeur += LargeurLettre(texte, *c) * kLignePoste;
			NkVec3f debut = poste.centre - poste.droite * (largeur * 0.5f);
			debut.y += i == 0 ? 0.05f : -0.16f;
			EcrireLigne(texte, vue, p, debut, lignes[i].CStr(), kLignePoste, poste.droite);
		}
	}

	// Le mètre virtuel : un trait jaune entre deux éléments, avec sa longueur en cm écrite au milieu.
	void DessinerMetres(NkRender2D *r2d, NkTextRenderer *texte, const nkxr::NkXrView &vue, const Panneau &p,
						const NkVector<piece::Element> &salle) {
		for (const piece::Cote &cote : kCotes) {
			NkVec3f a, b;
			if (!piece::Mesurer(salle, cote, a, b)) continue;
			Segment(r2d, vue, p, a, b, { 1.f, 0.9f, 0.1f, 1.f });
			const NkString cm = NkString::Format("%.0f cm", a.Distance(b) * 100.f);
			const NkVec3f milieu = (a + b) * 0.5f;
			EcrireLigne(texte, vue, p, { milieu.x, milieu.y + 0.05f, milieu.z }, cm.CStr(), 0.15f);
		}
	}

	// Écrit dans le journal, pour chaque cote, la valeur du ruban, celle de la scène et leur écart.
	void VerifierCotes(const NkVector<piece::Element> &salle) {
		for (const piece::Cote &cote : kCotes) {
			NkVec3f a, b;
			if (!piece::Mesurer(salle, cote, a, b)) {
				logger.Errorf("[VR42] metre : %s ou %s absent de la salle\n", cote.a, cote.b);
				continue;
			}
			const float32 scene = a.Distance(b), ecart = math::NkFabs(scene - cote.releve);
			logger.Infof("[VR42] metre : %s - %s : ruban %.3f m, scene %.3f m, ecart %.3e m, %s\n", cote.a, cote.b,
						 cote.releve, scene, ecart, ecart <= kTolerance ? "juste a 2 cm" : "FAUX");
		}
	}

	// Les premières images compilent les nuanceurs et créent les pipelines : elles ne disent rien du
	// régime normal. On les écarte des statistiques.
	constexpr usize kChauffe = 30;

	// Médiane, centile 99, pire image et images lentes, à partir d'une durée par image en ms.
	// temps[i] est la durée de l'image i + 1. nom dit ce qui est mesuré.
	void AfficherTemps(const char *nom, const NkVector<float64> &temps) {
		if (temps.Size() <= kChauffe) {
			logger.Infof("[VR42] %s : %llu images seulement, il en faut plus de %llu\n", nom,
						 (unsigned long long)temps.Size(), (unsigned long long)kChauffe);
			return;
		}
		// La pire image et son numéro, avant le tri qui perd l'ordre.
		usize pire = kChauffe;
		float64 somme = 0.0;
		for (usize i = kChauffe; i < temps.Size(); ++i) {
			if (temps[i] > temps[pire]) pire = i;
			somme += temps[i];
		}
		NkVector<float64> tries;
		for (usize i = kChauffe; i < temps.Size(); ++i) tries.PushBack(temps[i]);
		NkSort(tries.Data(), tries.Data() + tries.Size());

		const usize n = tries.Size();
		const float64 mediane = tries[(n - 1) / 2];
		const float64 centile99 = tries[(n - 1) * 99 / 100];
		logger.Infof("[VR42] %s sur %llu images (les %llu premieres ecartees) :\n", nom, (unsigned long long)n,
					 (unsigned long long)kChauffe);
		logger.Infof("[VR42]   moyenne %.3f ms, mediane %.3f ms, centile 99 %.3f ms, pire %.3f ms (image %llu)\n",
					 somme / (float64)n, mediane, centile99, temps[pire], (unsigned long long)(pire + 1));

		// Les numéros des images plus de deux fois plus longues que la médiane : si elles reviennent à
		// intervalle régulier, quelque chose suspend le programme à ce rythme.
		usize lentes = 0;
		for (usize i = kChauffe; i < temps.Size(); ++i) {
			if (temps[i] > 2.0 * mediane) {
				if (lentes < 20) logger.Infof("[VR42]   image lente : %llu (%.3f ms)\n", (unsigned long long)(i + 1), temps[i]);
				++lentes;
			}
		}
		logger.Infof("[VR42]   %llu images lentes (plus de 2 fois la mediane)\n", (unsigned long long)lentes);
	}

	// L'angle entre deux orientations, en degrés. On passe par la rotation qui mène de a à b
	// (conj(a) * b) et par atan2 : avec acos du produit scalaire, un angle de moins de 0.05 degré
	// s'arrondirait à zéro en float32, et l'erreur de prédiction se mesure justement en centièmes de degré.
	float64 AngleDegres(const NkQuatf &a, const NkQuatf &b) {
		const NkQuatf r = a.Conjugate() * b;
		const float64 vecteur = math::NkSqrt((float64)r.x * r.x + (float64)r.y * r.y + (float64)r.z * r.z);
		const float64 scalaire = math::NkFabs((float64)r.w);
		return math::NkDegreesFromRadians(2.0 * math::NkAtan2(vecteur, scalaire));
	}

	// Moyenne, médiane et maximum d'une liste d'erreurs en degrés, en notation scientifique.
	void AfficherErreur(const char *nom, NkVector<float64> erreurs) {
		if (erreurs.Empty()) return;
		float64 somme = 0.0;
		for (usize i = 0; i < erreurs.Size(); ++i) somme += erreurs[i];
		NkSort(erreurs.Data(), erreurs.Data() + erreurs.Size());
		const usize n = erreurs.Size();
		logger.Infof("[VR42]   %s : moyenne %.3e deg, mediane %.3e deg, max %.3e deg, sur %llu images\n", nom,
					 somme / (float64)n, erreurs[(n - 1) / 2], erreurs[n - 1], (unsigned long long)n);
	}

	uint64 LireImages(const NkEntryState &state) {
		for (usize i = 0; i + 1 < state.args.Size(); ++i) {
			uint64 n = 0;
			if (state.args[i] == "--images" && state.args[i + 1].ToUInt64(n)) return n;
		}
		return 0;
	}

	// L'écart interpupillaire demandé par --ipd, en mètres. 0.063 m si l'argument manque ou est illisible.
	float32 LireIpd(const NkEntryState &state) {
		for (usize i = 0; i + 1 < state.args.Size(); ++i) {
			float32 ipd = 0.f;
			if (state.args[i] == "--ipd" && state.args[i + 1].ToFloat(ipd) && ipd > 0.f) return ipd;
		}
		return 0.063f;
	}

	// Vrai si l'option nom est sur la ligne de commande (par exemple --sans-prediction).
	// Le mot qui suit l'argument nom, ou un mot vide.
	NkString LireMot(const NkEntryState &state, const char *nom) {
		for (usize i = 0; i + 1 < state.args.Size(); ++i)
			if (state.args[i] == nom) return state.args[i + 1];
		return "";
	}
	bool LireDrapeau(const NkEntryState &state, const char *nom) {
		for (usize i = 0; i < state.args.Size(); ++i) {
			if (state.args[i] == nom) return true;
		}
		return false;
	}

} // namespace

int nkmain(const NkEntryState &state) {
	const uint64 imagesMax = LireImages(state);
	const float32 ipdDemande = LireIpd(state);
	const bool sansPrediction = LireDrapeau(state, "--sans-prediction");
	const bool unOeil = LireDrapeau(state, "--un-oeil");
	const bool sansCache = LireDrapeau(state, "--sans-cache");
	gSansCache = sansCache;
	const uint32 nbYeux = unOeil ? 1u : (uint32)nkxr::NK_XR_EYE_COUNT;

	bool metreVisible = LireDrapeau(state, "--metre");
	const bool pbr = LireDrapeau(state, "--pbr");
	NkVector<piece::Element> salle;
	// L'étude : mêmes conditions pour tous, donc ni sauvegarde, ni mètre, ni chronos des postes, ni course avec Maj.
	const bool entrainement = LireDrapeau(state, "--entrainement"), etudie = LireDrapeau(state, "--etude"), protocole = entrainement || etudie;
	const NkString mode = LireMot(state, "--mode");
	etude::Essai essai;
	if (etudie && !etude::Preparer(kEssais, LireMot(state, "--etude"), LireMot(state, "--essai"), mode, essai)) return 9;
	if (entrainement && !mode.Empty() && mode != "continu" && mode != "saut") {
		logger.Errorf("[VR42] etude : --mode attend continu ou saut\n");
		return 9;
	}
	// Un essai de l'étude n'a qu'un mode : en saut, les touches de marche sont coupées. Hors de l'étude, les deux marchent.
	const bool marcheCoupee = protocole && mode == "saut", peutSauter = !protocole || mode == "saut";
	// Le chemin de la tête pendant l'essai. S'il existe déjà, sa ligne est peut-être dans essais-secours.csv : on n'écrase rien.
	const NkString fichierChemin = NkString::Format("etude/chemins/%s-%d.csv", essai.personne.CStr(), (int)essai.rang);
	if (etudie && NkFile::Exists(fichierChemin.CStr())) {
		logger.Errorf("[VR42] etude : %s existe deja, un essai refait prend le rang suivant\n", fichierChemin.CStr());
		return 9;
	}
	interaction::Chemin chemin;
	if (protocole) metreVisible = false;
	if (!piece::Charger(entrainement ? "data/entrainement.txt" : "data/salle.txt", salle)) return 6;
	// Pendant l'étude, des clients sont déjà assis : ce sont des obstacles comme les autres.
	const bool joueurs = etudie || (LireDrapeau(state, "--joueurs") && !entrainement);
	if (joueurs && !piece::Charger("data/joueurs.txt", salle)) return 6;
	logger.Infof("[VR42] salle : %llu elements charges\n", (unsigned long long)salle.Size());
	if (!entrainement) VerifierCotes(salle);
	const NkVector<piece::Obstacle> obstacles = piece::Obstacles(salle);
	logger.Infof("[VR42] deplacement : %llu obstacles\n", (unsigned long long)obstacles.Size());
	if (!interaction::PositionLibre(obstacles, kDepart))
		logger.Errorf("[VR42] deplacement : le depart est dans un obstacle, le joueur ne pourra pas bouger\n");

	NkVector<temps::Poste> postes; // leurs panneaux s'ajoutent à la salle
	if (!protocole && !temps::Charger("data/postes.txt", salle, postes)) return 8;
	const NkVector<piece::Element> solides = piece::Solides(salle);
	interaction::Saisie saisie;
	int32 remplies = interaction::CompterPlaces(salle, saisie);

	NkWindowConfig cfg;
	cfg.title = "VR-42 (simulateur NKXR) - Echap libere la souris, un clic la reprend";
	cfg.width = 1600; // assez de pixels par oeil pour qu'un panneau lisible garde une taille raisonnable
	cfg.height = 800;
	cfg.centered = true;
	cfg.vsync = true;
	NkWindow fenetre(cfg);
	if (!fenetre.IsValid()) {
		logger.Errorf("[VR42] la fenetre n'a pas pu s'ouvrir\n");
		return 1;
	}

	// La session XR : le simulateur par défaut. L'IPD est posé après les variables d'environnement,
	// pour que --ipd l'emporte sur NK_XR_SIM_IPD.
	nkxr::NkXrSessionDesc xd;
	xd.window = &fenetre;
	nkxr::NkXrApplyEnvOverrides(xd);
	xd.ipdMeters = ipdDemande;
	nkxr::NkXrSession *session = nkxr::NkXrSession::Create(xd);
	if (session == nullptr) {
		logger.Errorf("[VR42] la session XR a ete refusee\n");
		return 2;
	}

	// La main droite : où elle est et ce qu'elle montre, et le bouton pour attraper (clic droit dans le simulateur).
	nkxr::NkXrActionSet actions;
	const nkxr::NkXrActionHandle viser = actions.CreateAction(
		{ "viser", nkxr::NkXrActionType::NK_XR_ACTION_POSE, nkxr::NkXrActionUsage::NK_XR_USAGE_AIM_POSE });
	const nkxr::NkXrActionHandle attraper = actions.CreateAction(
		{ "attraper", nkxr::NkXrActionType::NK_XR_ACTION_BOOL, nkxr::NkXrActionUsage::NK_XR_USAGE_GRAB });
	const nkxr::NkXrActionHandle appuyer = actions.CreateAction( // clic gauche : le bouton d'une télécommande
		{ "appuyer", nkxr::NkXrActionType::NK_XR_ACTION_BOOL, nkxr::NkXrActionUsage::NK_XR_USAGE_SELECT });
	if (!session->AttachActionSet(actions)) logger.Errorf("[VR42] les actions de la main ont ete refusees\n");
	NkVector<piece::Element> reperes; // ce que la main montre, dessiné par-dessus la salle

	NkDeviceInitInfo devInit{};
	devInit.surface = fenetre.GetSurfaceDesc();
	devInit.width = fenetre.GetSize().x;
	devInit.height = fenetre.GetSize().y;
	// La couche de validation vérifie chaque appel graphique et écrit les fautes au journal. Elle ralentit : jamais pour mesurer.
	const bool validation = LireDrapeau(state, "--validation");
	devInit.context.vulkan.validationLayers = devInit.context.vulkan.debugMessenger = validation;
	devInit.context.dx11.debugDevice = validation;
	NkIDevice *device = NkDeviceFactory::CreateAutoDetect(devInit);
	if (device == nullptr) {
		logger.Errorf("[VR42] aucune API graphique disponible\n");
		nkxr::NkXrSession::Destroy(session);
		return 3;
	}
	NkRenderer *rEcran = NkRenderer::Create(device, NkRendererConfig::For2D(devInit.api, devInit.width, devInit.height));
	if (rEcran == nullptr || !rEcran->Initialize()) {
		logger.Errorf("[VR42] le renderer n'a pas pu s'initialiser\n");
		nkxr::NkXrSession::Destroy(session);
		NkDeviceFactory::Destroy(device);
		return 4;
	}
	logger.Infof("[VR42] API graphique : %s ; systeme XR : %s ; IPD demande : %.4f m ; image dessinee %s prediction\n",
				 NkGraphicsApiName(devInit.api), session->GetSystemInfo().systemName, ipdDemande,
				 sansPrediction ? "sans" : "avec");
	// Les réglages du simulateur lus dans l'environnement (NK_XR_SIM_LATENCY_MS, NK_XR_SIM_HZ) : sans cette ligne,
	// rien dans le journal ne dit avec quelle latence une mesure a été faite.
	logger.Infof("[VR42] simulateur : latence %.1f ms, cadence annoncee %.1f Hz\n",
				 (double)xd.simulator.latencySeconds * 1000.0, (double)xd.simulator.displayHz);

	// Le son placé : un bip qui part du panneau du poste dont le temps payé est fini.
	audio::AudioEngine &moteur = audio::AudioEngine::Instance();
	const bool audioOk = moteur.Initialize();
	audio::AudioSample bip = audio::AudioGenerator::GenerateTone(880.f, 0.3f);
	audio::VoiceParams vp;
	vp.source3d.positional = true;
	vp.source3d.minDistance = 1.0f;
	vp.source3d.maxDistance = 100.0f;
	vp.fadeInTime = 0.01f; // sans ce petit fondu, le bip commence par un claquement
	// La réponse à F5 et F9, sans place dans la salle : aigu si c'est fait, grave si c'est refusé.
	audio::AudioSample aigu = audio::AudioGenerator::GenerateTone(1320.f, 0.15f), grave = audio::AudioGenerator::GenerateTone(220.f, 0.4f);
	audio::VoiceParams reponse;
	reponse.fadeInTime = 0.01f;
	logger.Infof("[VR42] son : moteur audio %s, %llu postes avec un temps paye\n", audioOk ? "demarre" : "absent",
				 (unsigned long long)postes.Size());

	const float32 demi = (float32)devInit.width * 0.5f;
	const Panneau panneaux[nkxr::NK_XR_EYE_COUNT] = { { 0.f, 0.f, demi, (float32)devInit.height },
													  { demi, 0.f, demi, (float32)devInit.height } };
	nkxr::NkXrView vues[nkxr::NK_XR_EYE_COUNT];
	piece::Oeil yeux[nkxr::NK_XR_EYE_COUNT];
	const char *const nomsYeux[nkxr::NK_XR_EYE_COUNT] = { "oeil_gauche", "oeil_droit" };
	for (uint32 oeil = 0; oeil < nbYeux; ++oeil) {
		if (piece::CreerOeil(device, rEcran, devInit.width / 2, devInit.height, nomsYeux[oeil], pbr, yeux[oeil]))
			continue;
		logger.Errorf("[VR42] le moteur 3D de %s a ete refuse\n", nomsYeux[oeil]);
		return 7;
	}
	uint64 image = 0, vuesLocalisees = 0;
	float32 ecartMax = 0.f; // le plus grand écart vu entre l'IPD demandé et la distance réelle des deux yeux
	NkVector<float64> tempsImage;  // durée de chaque image, en ms, d'un tour de boucle au suivant
	NkVector<float64> tempsTravail; // en ms, de WaitFrame à Present, sans l'attente de l'écran dans BeginFrame
	NkVector<float64> tempsDessin;
	NkChrono chronoImage;
	// Prédiction : à chaque image, on garde l'orientation prédite, l'orientation mesurée « maintenant » et
	// l'instant visé. Quand cet instant est passé, on compare les deux à l'orientation mesurée alors.
	// On ne compare pas à l'image suivante : le simulateur prédit pour 13.9 ms (72 Hz), l'écran en
	// affiche une toutes les 6.9 ms (144 Hz), la prédiction serait jugée trop tôt.
	struct Prediction {
		nkxr::NkXrTime cible;
		NkQuatf predite, mesuree;
	};
	NkVector<Prediction> enAttente;
	TaillePanneau taillePanneau{};
	bool panneauPret = false;
	usize prochaine = 0; // la plus ancienne prédiction pas encore jugée
	// Le simulateur avance la tête sans connaître la salle. corps est la place du joueur dans la salle : il reprend
	// chaque pas de la tête, sauf ce qu'un obstacle refuse.
	NkVec3f corps, tetePrecedente;
	float32 distanceDemandee = 0.f, distanceParcourue = 0.f;
	NkVector<float64> erreurAvec, erreurSans, avance, retard; // degrés, degrés, ms, ms
	// La tête suit la souris : si le curseur sort de la fenêtre, un clic ouvre une autre application. On l'enferme donc
	// dans la fenêtre et on le cache. Pas pendant une mesure automatique (--images), qui n'a pas besoin de la souris.
	bool sourisPrise = false;
	const auto tenirSouris = [&](bool tenir) {
		if (imagesMax != 0) return;
		fenetre.ClipMouseToClient(tenir);
		// ShowMouse compte les appels : cacher deux fois demanderait de montrer deux fois. On ne l'appelle qu'au changement.
		if (tenir != sourisPrise) fenetre.ShowMouse(!tenir);
		sourisPrise = tenir;
	};
	tenirSouris(true);
	NkChrono chronoPostes;
	float64 dureeEntrainement = 0.0;
	bool sautPrepare = false; // vrai tant que E est enfoncée : le saut part quand on la lâche
	float32 fermeture = -1.f; // l'étude ferme le programme seule : les secondes qui restent, négatif tant que rien n'est fini
	// Écrit la ligne de l'essai. Si le fichier est ouvert dans Excel, elle va dans un autre : un essai ne se refait pas.
	const auto finirEssai = [&](bool abandon) {
		etude::Terminer(essai, salle, abandon);
		logger.Infof("[VR42] etude : %s", etude::Ligne(essai).CStr());
		NkDirectory::CreateRecursive("etude/chemins");
		if (!interaction::Ecrire(fichierChemin.CStr(), chemin)) logger.Errorf("[VR42] etude : le chemin ne s'ecrit pas dans %s\n", fichierChemin.CStr());
		if (!etude::Ecrire(kEssais, essai)) {
			const bool secours = etude::Ecrire("etude/essais-secours.csv", essai);
			logger.Errorf("[VR42] etude : %s est bloque, ligne ecrite dans etude/essais-secours.csv : %s\n", kEssais, secours ? "oui" : "NON, elle est au-dessus");
		}
		if (audioOk) moteur.Play(abandon ? grave : aigu, reponse);
		fermeture = etude::kDureeChemin;
	};
	bool tourne = true;
	while (tourne && fenetre.IsOpen()) {
		NkEvent *ev = nullptr;
		while (NkEvents().PollEvent(ev)) {
			if (ev->As<NkWindowCloseEvent>() != nullptr) tourne = false;
			if (auto *touche = ev->As<NkKeyPressEvent>()) {
				if (touche->GetKey() == NkKey::NK_M && !protocole) metreVisible = !metreVisible;
				if (touche->GetKey() == NkKey::NK_ESCAPE) tenirSouris(false);
				if (!protocole && (touche->GetKey() == NkKey::NK_F5 || touche->GetKey() == NkKey::NK_F9)) {
					bool fait = false;
					if (touche->GetKey() == NkKey::NK_F9) {
						fait = piece::Recharger(kArrangement, salle);
						if (fait) saisie = interaction::Saisie{}; // la main se vide : l'objet tenu est retourné à sa place
						if (fait) logger.Infof("[VR42] sauvegarde : %s recharge\n", kArrangement);
					} else if (saisie.tenu >= 0) logger.Infof("[VR42] sauvegarde : pose d'abord ce que tu tiens\n");
					else {
						fait = piece::Enregistrer(kArrangement, salle);
						logger.Infof("[VR42] sauvegarde : %s %s\n", kArrangement, fait ? "enregistre" : "impossible a ecrire");
					}
					remplies = interaction::CompterPlaces(salle, saisie);
					if (audioOk) moteur.Play(fait ? aigu : grave, reponse);
				}
			}
			if (ev->As<NkWindowFocusLostEvent>() != nullptr) tenirSouris(false); // Alt+Tab, ou une autre fenêtre devant
			if (ev->As<NkMouseButtonPressEvent>() != nullptr) tenirSouris(true);
		}
		nkxr::NkXrEvent xe;
		while (session->PollEvent(xe)) {
			if (xe.type == nkxr::NkXrEventType::NK_XR_EVENT_STATE_CHANGED &&
				xe.state == nkxr::NkXrSessionState::NK_XR_STATE_READY)
				session->Begin();
		}
		if (!tourne) break;
		// Une fenêtre réduite a une taille de 0. Demander à Vulkan une image de cette taille fait planter le pilote : on
		// attend sans dessiner.
		if (fenetre.IsMinimized()) {
			if (sourisPrise) tenirSouris(false); // Windows n'annonce pas toujours la perte du focus dans ce cas
			NkChrono::Sleep((int64)20);
			continue;
		}

		// Le temps payé baisse avec l'horloge, pas avec le nombre d'images.
		const float32 dt = (float32)(chronoPostes.Reset().ToMilliseconds() * 1e-3);
		for (usize i = 0; i < postes.Size(); ++i) {
			const bool fini = postes[i].reste <= 0.f;
			const bool sonner = temps::Ecouler(postes[i], dt);
			salle[postes[i].affiche].type = temps::TypeAffiche(postes[i]);
			if (!fini && postes[i].reste <= 0.f) logger.Infof("[VR42] poste %s : temps paye fini\n", postes[i].nom.CStr());
			if (!sonner || !audioOk) continue;
			vp.source3d.position[0] = postes[i].centre.x;
			vp.source3d.position[1] = postes[i].centre.y;
			vp.source3d.position[2] = postes[i].centre.z;
			moteur.Play(bip, vp);
		}

		if (entrainement && fermeture < 0.f && (dureeEntrainement += dt) > etude::kDureeEntrainement) {
			if (audioOk) moteur.Play(aigu, reponse);
			fermeture = 1.f;
		}
		if (fermeture >= 0.f && (fermeture -= dt) < 0.f) break;

		bool vuesOk = false;
		nkxr::NkXrFrameState fs;
		const bool xrImage = session->WaitFrame(fs);
		NkChrono chronoTravail; // part d'ici : l'attente de WaitFrame est finie
		if (xrImage) {
			session->BeginFrame();
			const nkxr::NkXrSpace scene(nkxr::NkXrSpaceType::NK_XR_SPACE_STAGE);
			// Deux poses par image : celle de maintenant, et celle prédite pour l'instant où l'image sera vue.
			const nkxr::NkXrTime maintenant = nkxr::NkXrSession::Now();
			nkxr::NkXrView vuesMaintenant[nkxr::NK_XR_EYE_COUNT], vuesPredites[nkxr::NK_XR_EYE_COUNT];
			vuesOk = session->LocateViews(scene, maintenant, vuesMaintenant) &&
					 session->LocateViews(scene, fs.predictedDisplayTime, vuesPredites);
			if (vuesOk) {
				// Juge les prédictions dont l'instant visé est passé. retard : de combien on le juge après.
				while (prochaine < enAttente.Size() && enAttente[prochaine].cible <= maintenant) {
					const Prediction &p = enAttente[prochaine];
					erreurAvec.PushBack(AngleDegres(p.predite, vuesMaintenant[0].orientation));
					erreurSans.PushBack(AngleDegres(p.mesuree, vuesMaintenant[0].orientation));
					retard.PushBack((float64)(maintenant - p.cible) * 1e-6); // ns -> ms
					++prochaine;
				}
				enAttente.PushBack({ fs.predictedDisplayTime, vuesPredites[0].orientation, vuesMaintenant[0].orientation });
				avance.PushBack((float64)(fs.predictedDisplayTime - maintenant) * 1e-6);
				// Le pas vient de la pose de maintenant. La position prédite est 3.5 cm devant quand on marche (2.5 m/s
				// pendant 13.9 ms) : elle reculerait d'un coup à l'arrêt. La rotation, elle, reste prédite.
				const NkVec3f tete = (vuesMaintenant[0].position + vuesMaintenant[1].position) * 0.5f;
				if (vuesLocalisees == 0) {
					corps = tete + kDepart;
					interaction::Noter(chemin, 0.0, corps, false); // le chemin commence au départ, pas à l'arrivée du premier saut
				}
				else {
					const NkVec3f avant = corps;
					NkVec3f pas = tete - tetePrecedente;
					// Avec Maj, le simulateur va 3 fois plus vite. Le protocole demande une vitesse constante.
					if (protocole && NkInput.IsShiftDown()) pas = pas * (1.f / 3.f);
					if (protocole) pas.y = 0.f; // Espace et C montent et descendent la tête dans le simulateur : pas pendant l'étude
					if (marcheCoupee) pas = { 0.f, 0.f, 0.f };
					corps = interaction::Avancer(obstacles, corps, pas);
					distanceDemandee += pas.Len();
					distanceParcourue += avant.Distance(corps);
					if (etudie) etude::Suivre(essai, dt, pas, corps - avant);
				}
				tetePrecedente = tete;
				for (uint32 oeil = 0; oeil < nkxr::NK_XR_EYE_COUNT; ++oeil)
					vues[oeil] = sansPrediction ? vuesMaintenant[oeil] : vuesPredites[oeil];
				// Chaque oeil garde sa place par rapport au milieu des deux, et ce milieu est posé sur le corps.
				const NkVec3f decalage = corps - (vues[0].position + vues[1].position) * 0.5f;
				vues[0].position = vues[0].position + decalage;
				vues[1].position = vues[1].position + decalage;

				// La main suit le même décalage que les yeux, et la même pose, prédite ou non.
				nkxr::NkXrPose main;
				reperes.Clear();
				bool saute = false; // vrai à l'image où le joueur arrive d'un saut
				if (session->SyncActions() &&
					session->LocateActionPose(viser, scene, sansPrediction ? maintenant : fs.predictedDisplayTime, main)) {
					const NkVec3f place = main.position + decalage, direction = main.orientation * NkVec3f(0.f, 0.f, -1.f);
					interaction::Viser(solides, salle, corps, place, direction, saisie);
					nkxr::NkXrActionStateBool bouton;
					const int32 avant = saisie.tenu; // changed et current : l'instant où on appuie, pas tant qu'on tient
					if (session->GetActionStateBool(attraper, bouton) && bouton.changed && bouton.current) {
						if (!interaction::Cliquer(salle, saisie))
							logger.Infof("[VR42] saisie : %s\n", avant < 0 ? "rien a prendre ici" : "pose refusee ici");
						else if (avant < 0) logger.Infof("[VR42] saisie : %s prise\n", salle[saisie.tenu].nom.CStr());
						else if (salle[avant].type != "manette") logger.Infof("[VR42] saisie : %s posee\n", salle[avant].nom.CStr());
						else {
							const piece::Element &m = salle[avant];
							const float32 ecart = interaction::EcartPlace(salle, m);
							logger.Infof("[VR42] saisie : %s posee en (%.3f, %.3f, %.3f), a %.3e m d'une place, %s\n", m.nom.CStr(),
										 m.centre.x, m.centre.y, m.centre.z, ecart,
										 ecart <= interaction::kTolerancePose ? "bien posee" : "MAL POSEE");
						}
						remplies = interaction::CompterPlaces(salle, saisie);
					}
					if (session->GetActionStateBool(appuyer, bouton) && bouton.changed && bouton.current) {
						const piece::Element *appareil = interaction::Telecommander(salle, saisie);
						if (appareil != nullptr)
							logger.Infof("[VR42] telecommande : %s %s\n", appareil->nom.CStr(), piece::EstAllume(*appareil) ? "en marche" : "a l'arret");
						// Main vide : le chrono du poste dont le panneau est en jaune.
						for (usize i = 0; i < postes.Size() && saisie.tenu < 0; ++i) {
							if (postes[i].affiche != saisie.appareil) continue;
							temps::Appuyer(postes[i]);
							logger.Infof("[VR42] poste %s : chrono %s, %s\n", postes[i].nom.CStr(), postes[i].lance ? "lance" : "arrete",
										 temps::Ecrire(postes[i].reste).CStr());
						}
					}
					// Main vide : un point bleu, sauf si un objet est visé (il devient jaune). Main pleine : l'endroit où
					// l'objet se poserait, vert s'il est permis, rouge sinon.
					if (saisie.tenu >= 0) {
						const NkVec3f t = salle[saisie.tenu].taille;
						if (saisie.accroche) // debout sur son support : hauteur et longueur échangées
							reperes.PushBack({ "pose_permise", "repere", saisie.arrivee, { t.x, t.z, t.y } });
						else
							reperes.PushBack({ saisie.permis ? "pose_permise" : "pose_refusee", "repere",
											   saisie.arrivee - NkVec3f(0.f, t.y * 0.5f - 0.006f, 0.f), { t.x, 0.008f, t.z } });
					} else if (saisie.vise < 0 && saisie.touche)
						reperes.PushBack({ "pointeur", "repere", saisie.arrivee, { 0.015f, 0.015f, 0.015f } });
					// E enfoncée : un disque au sol montre où l'on arriverait, vert ou rouge. E lâchée : on saute.
					const bool enfoncee = peutSauter && NkInput.IsKeyDown(NkKey::NK_E);
					if (enfoncee || sautPrepare) {
						NkVec3f cible, arrivee = corps;
						interaction::ResultatSaut saut = interaction::ResultatSaut::PasDeSol;
						if (interaction::VisserSol(place, direction, 0.f, cible)) saut = interaction::Sauter(obstacles, corps, cible, arrivee);
						const bool pasDeSol = saut == interaction::ResultatSaut::PasDeSol;
						saute = !enfoncee && saut == interaction::ResultatSaut::Fait;
						if (enfoncee && !pasDeSol)
							reperes.PushBack({ saut == interaction::ResultatSaut::Fait ? "saut_permis" : "saut_refuse", "repere",
											   { cible.x, 0.01f, cible.z }, { 0.40f, 0.02f, 0.40f } });
						if (!enfoncee) {
							const float32 longueur = corps.Distance(arrivee);
							if (etudie && !pasDeSol) etude::NoterSaut(essai, !saute, longueur);
							if (audioOk && !saute) moteur.Play(grave, reponse); // derrière un mur, le disque rouge ne se voit pas
							logger.Infof("[VR42] saut : %s, %.3f m, en (%.3f, %.3f)\n",
										 saute ? "fait" : pasDeSol ? "pas de sol vise a moins de 8 m" : saut == interaction::ResultatSaut::Interdit ? "refuse, dans un obstacle" : "refuse, derriere un obstacle",
										 longueur, arrivee.x, arrivee.z);
							corps = arrivee;
						}
					}
					sautPrepare = enfoncee;
				}
				if (etudie && essai.commence && !essai.fini) interaction::Noter(chemin, essai.temps, corps, saute);
				if (etudie && essai.fini) interaction::Marques(chemin, 0.f, reperes); // le chemin parcouru, au sol, jusqu'à la fermeture
				if (etudie && essai.commence && !essai.fini) {
					if (etude::ToutPose(salle, saisie)) finirEssai(false);
					else if (essai.temps > etude::kDureeMax) finirEssai(true);
				}
				++vuesLocalisees;
				// La distance entre les deux yeux doit rester égale à l'IPD demandé, quelle que soit la tête.
				const float32 ecart = math::NkFabs(vues[0].position.Distance(vues[1].position) - ipdDemande);
				if (ecart > ecartMax) ecartMax = ecart;
				// L'auditeur est la tête : sa position (le milieu des deux yeux) et son orientation, à chaque image.
				// Sans l'orientation, le son ne tournerait pas avec la tête.
				if (audioOk) {
					const NkVec3f milieu = (vues[0].position + vues[1].position) * 0.5f;
					const NkVec3f avant = vues[0].orientation * NkVec3f(0.f, 0.f, -1.f);
					const NkVec3f haut = vues[0].orientation * NkVec3f(0.f, 1.f, 0.f);
					moteur.SetListenerPosition(milieu.x, milieu.y, milieu.z);
					moteur.SetListenerOrientation(avant.x, avant.y, avant.z, haut.x, haut.y, haut.z);
				}
				// Le champ de vision ne change pas : la taille du panneau se calcule une fois, à la première vue.
				if (!panneauPret) {
					taillePanneau = CalculerPanneau(rEcran->GetTextRenderer(), vues[0], panneaux[0]);
					panneauPret = true;
					const float32 pixelsParDegre = PixelsParRadian(vues[0], panneaux[0]) * 3.14159265f / 180.f;
					logger.Infof("[VR42] panneau : lettre de %.1f mm, %.2f x %.2f m, a %.2f m ; %.2f pixels par degre\n",
								 taillePanneau.lettre * 1000.f, taillePanneau.largeur, taillePanneau.hauteur, kDistanceLecture,
								 pixelsParDegre);
				}
			}
		}

		// BeginFrame attend qu'une image de la chaîne d'affichage soit libre : c'est là qu'on attend l'écran.
		// Le travail se compte en deux morceaux, avant et après cette attente.
		const float64 travailAvant = chronoTravail.Elapsed().ToMilliseconds();
		if (rEcran->BeginFrame()) {
			NkChrono chronoDessin;
			if (auto *r2d = rEcran->GetRender2D()) {
				for (uint32 oeil = 0; oeil < nbYeux; ++oeil) {
					if (vuesOk) {
						piece::DessinerSalle(yeux[oeil], rEcran->GetCmd(), vues[oeil], salle, reperes);
						r2d->DrawImage(yeux[oeil].image->GetColorResult(),
									   { panneaux[oeil].x, panneaux[oeil].y, panneaux[oeil].l, panneaux[oeil].h });
						if (metreVisible) DessinerMetres(r2d, rEcran->GetTextRenderer(), vues[oeil], panneaux[oeil], salle);
						if (panneauPret && !entrainement)
							DessinerPanneau(r2d, rEcran->GetTextRenderer(), vues[oeil], panneaux[oeil], taillePanneau, solides);
						for (usize i = 0; i < postes.Size(); ++i)
							EcrirePoste(rEcran->GetTextRenderer(), vues[oeil], panneaux[oeil], postes[i], solides);
					} else
						r2d->FillRect({ panneaux[oeil].x, panneaux[oeil].y, panneaux[oeil].l, panneaux[oeil].h },
									  { 0.2f, 0.05f, 0.05f, 1.f });
				}
			}
			const float64 dessinMs = chronoDessin.Elapsed().ToMilliseconds();
			tempsTravail.PushBack(travailAvant + dessinMs);
			tempsDessin.PushBack(dessinMs);
			rEcran->Present(); // Present AVANT EndFrame : Present soumet l'image
			rEcran->EndFrame();
		}

		if (xrImage) {
			nkxr::NkXrFrameEndInfo fe;
			fe.displayTime = fs.predictedDisplayTime;
			session->EndFrame(fe);
		}

		// Reset rend le temps écoulé depuis le tour précédent et repart de zéro.
		tempsImage.PushBack(chronoImage.Reset().ToMilliseconds());

		++image;
		if (imagesMax != 0 && image >= imagesMax) tourne = false;
	}

	if (etudie && essai.commence && !essai.fini) finirEssai(true); // fermer la fenêtre avant la fin : un abandon
	tenirSouris(false); // sinon le curseur pourrait rester enfermé après la fin du programme

	logger.Infof("[VR42] %llu images, vues localisees : %llu\n", (unsigned long long)image,
				 (unsigned long long)vuesLocalisees);
	logger.Infof("[VR42] ecart max entre IPD demande et distance des yeux : %.3e m\n", (double)ecartMax);
	logger.Infof("[VR42] deplacement : %.2f m demandes, %.2f m parcourus, arrivee en (%.2f, %.2f, %.2f), place %s\n",
				 distanceDemandee, distanceParcourue, corps.x, corps.y, corps.z,
				 interaction::PositionLibre(obstacles, corps) ? "libre" : "INTERDITE");
	int32 teles = 0, clims = 0;
	for (usize i = 0; i < salle.Size(); ++i) {
		if (salle[i].type == "tele_allume") ++teles;
		if (salle[i].type == "climatiseur_allume") ++clims;
	}
	logger.Infof("[VR42] ouverture : %d manettes en place, %d teles et %d climatiseurs en marche\n", remplies, teles, clims);
	AfficherTemps("temps d'image", tempsImage);
	AfficherTemps("temps de travail (sans l'attente de l'ecran)", tempsTravail);
	AfficherTemps("temps de dessin seul", tempsDessin);
	logger.Infof("[VR42] yeux dessines : %u, ecriture des lettres : %s", (unsigned)nbYeux, gSansCache ? "avant (sans cache)" : "optimisee (cache)");
	if (!avance.Empty()) {
		float64 somme = 0.0;
		for (usize i = 0; i < avance.Size(); ++i) somme += avance[i];
		logger.Infof("[VR42] prediction : la pose est demandee en moyenne %.3f ms dans le futur\n",
					 somme / (float64)avance.Size());
	}
	if (!retard.Empty()) {
		float64 somme = 0.0;
		for (usize i = 0; i < retard.Size(); ++i) somme += retard[i];
		logger.Infof("[VR42] erreur d'orientation a l'instant vise (jugee en moyenne %.3f ms apres cet instant) :\n",
					 somme / (float64)retard.Size());
	}
	AfficherErreur("avec prediction", erreurAvec);
	AfficherErreur("sans prediction", erreurSans);
	if (audioOk) moteur.Shutdown();
	nkxr::NkXrSession::Destroy(session);
	for (uint32 oeil = 0; oeil < nbYeux; ++oeil) NkRenderer::Destroy(yeux[oeil].moteur);
	NkRenderer::Destroy(rEcran);
	NkDeviceFactory::Destroy(device);
	return vuesLocalisees > 0 ? 0 : 5;
}
