// VR-42 : la tête et les deux yeux dans le simulateur NKXR.
// Point de départ : l'exemple MonProjetVR du kit R3D 1.1.0 (voir CREDITS.md).
//
// Chaque image :
//   1. NKXR : WaitFrame, BeginFrame, LocateViews (la pose et le champ de vision de chaque oeil) ;
//   2. NKRenderer : pour chaque oeil, un sol en grille et un cube en fil de fer, projetés avec la pose
//      de l'oeil, dessinés en 2D dans sa moitié de fenêtre ;
//   3. NKXR : EndFrame.
// À la fermeture, le journal donne le temps d'image : moyenne, médiane, centile 99, pire image, images lentes.
//
// Arguments (facultatifs) :
//   --ipd M      écart interpupillaire en mètres (défaut 0.063)
//   --images N   s'arrête seul après N images
//   --sans-prediction   dessine avec la pose de maintenant au lieu de la pose prédite
// Variable utile : NK_XR_SIM_LATENCY_MS=20 fait rendre au simulateur une pose vieille de 20 ms.

#include "NKWindow/NKMain.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowConfig.h"
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKLogger/NkLog.h"
#include "NKMath/NkFunctions.h"
#include "NKTime/NkChrono.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/Utilities/NkSort.h"

#include "NKRHI/Core/NkDeviceFactory.h"
#include "NKRenderer/NkRenderer.h"
#include "NKRenderer/Tools/Render2D/NkRender2D.h"

#include "NKXR/NKXR.h"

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

	// Ce que voit un oeil : une grille au sol et un cube d'un mètre, à trois mètres devant.
	void DessinerOeil(NkRender2D *r2d, const nkxr::NkXrView &vue, const Panneau &p) {
		r2d->FillRect({ p.x, p.y, p.l, p.h }, { 0.06f, 0.07f, 0.10f, 1.f });
		const NkVec4f grille = { 0.30f, 0.32f, 0.38f, 1.f };
		for (int32 i = -4; i <= 4; ++i) {
			const float32 k = (float32)i;
			Segment(r2d, vue, p, { k, 0.f, -8.f }, { k, 0.f, 0.f }, grille);
			Segment(r2d, vue, p, { -4.f, 0.f, k - 4.f }, { 4.f, 0.f, k - 4.f }, grille);
		}
		const NkVec4f orange = { 0.95f, 0.60f, 0.20f, 1.f };
		const float32 x0 = -0.5f, x1 = 0.5f, y0 = 0.f, y1 = 1.f, z0 = -3.5f, z1 = -2.5f;
		const NkVec3f c[8] = { { x0, y0, z0 }, { x1, y0, z0 }, { x1, y1, z0 }, { x0, y1, z0 },
							   { x0, y0, z1 }, { x1, y0, z1 }, { x1, y1, z1 }, { x0, y1, z1 } };
		const int32 aretes[12][2] = { { 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 0 }, { 4, 5 }, { 5, 6 },
									  { 6, 7 }, { 7, 4 }, { 0, 4 }, { 1, 5 }, { 2, 6 }, { 3, 7 } };
		for (int32 a = 0; a < 12; ++a) Segment(r2d, vue, p, c[aretes[a][0]], c[aretes[a][1]], orange);
		r2d->DrawRect({ p.x, p.y, p.l, p.h }, { 0.5f, 0.5f, 0.55f, 1.f }, 1.f);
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

	NkWindowConfig cfg;
	cfg.title = "VR-42 (simulateur NKXR)";
	cfg.width = 960;
	cfg.height = 480;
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

	NkDeviceInitInfo devInit{};
	devInit.surface = fenetre.GetSurfaceDesc();
	devInit.width = fenetre.GetSize().x;
	devInit.height = fenetre.GetSize().y;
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

	const float32 demi = (float32)devInit.width * 0.5f;
	const Panneau panneaux[nkxr::NK_XR_EYE_COUNT] = { { 0.f, 0.f, demi, (float32)devInit.height },
													  { demi, 0.f, demi, (float32)devInit.height } };
	nkxr::NkXrView vues[nkxr::NK_XR_EYE_COUNT];
	uint64 image = 0, vuesLocalisees = 0;
	float32 ecartMax = 0.f; // le plus grand écart vu entre l'IPD demandé et la distance réelle des deux yeux
	NkVector<float64> tempsImage;  // durée de chaque image, en ms, d'un tour de boucle au suivant
	NkVector<float64> tempsTravail; // en ms, de WaitFrame à Present, sans l'attente de l'écran dans BeginFrame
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
	usize prochaine = 0; // la plus ancienne prédiction pas encore jugée
	NkVector<float64> erreurAvec, erreurSans, avance, retard; // degrés, degrés, ms, ms
	bool tourne = true;
	while (tourne && fenetre.IsOpen()) {
		NkEvent *ev = nullptr;
		while (NkEvents().PollEvent(ev)) {
			if (ev->As<NkWindowCloseEvent>() != nullptr) tourne = false;
		}
		nkxr::NkXrEvent xe;
		while (session->PollEvent(xe)) {
			if (xe.type == nkxr::NkXrEventType::NK_XR_EVENT_STATE_CHANGED &&
				xe.state == nkxr::NkXrSessionState::NK_XR_STATE_READY)
				session->Begin();
		}
		if (!tourne) break;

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
				for (uint32 oeil = 0; oeil < nkxr::NK_XR_EYE_COUNT; ++oeil)
					vues[oeil] = sansPrediction ? vuesMaintenant[oeil] : vuesPredites[oeil];
				++vuesLocalisees;
				// La distance entre les deux yeux doit rester égale à l'IPD demandé, quelle que soit la tête.
				const float32 ecart = math::NkFabs(vues[0].position.Distance(vues[1].position) - ipdDemande);
				if (ecart > ecartMax) ecartMax = ecart;
			}
		}

		// BeginFrame attend qu'une image de la chaîne d'affichage soit libre : c'est là qu'on attend l'écran.
		// Le travail se compte en deux morceaux, avant et après cette attente.
		const float64 travailAvant = chronoTravail.Elapsed().ToMilliseconds();
		if (rEcran->BeginFrame()) {
			NkChrono chronoDessin;
			if (auto *r2d = rEcran->GetRender2D()) {
				for (uint32 oeil = 0; oeil < nkxr::NK_XR_EYE_COUNT; ++oeil) {
					if (vuesOk)
						DessinerOeil(r2d, vues[oeil], panneaux[oeil]);
					else
						r2d->FillRect({ panneaux[oeil].x, panneaux[oeil].y, panneaux[oeil].l, panneaux[oeil].h },
									  { 0.2f, 0.05f, 0.05f, 1.f });
				}
			}
			tempsTravail.PushBack(travailAvant + chronoDessin.Elapsed().ToMilliseconds());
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

	logger.Infof("[VR42] %llu images, vues localisees : %llu\n", (unsigned long long)image,
				 (unsigned long long)vuesLocalisees);
	logger.Infof("[VR42] ecart max entre IPD demande et distance des yeux : %.3e m\n", (double)ecartMax);
	AfficherTemps("temps d'image", tempsImage);
	AfficherTemps("temps de travail (sans l'attente de l'ecran)", tempsTravail);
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
	nkxr::NkXrSession::Destroy(session);
	NkRenderer::Destroy(rEcran);
	NkDeviceFactory::Destroy(device);
	return vuesLocalisees > 0 ? 0 : 5;
}
