#include "rendu.h"

#include "NKRHI/Core/NkIDevice.h"
#include "NKRenderer/Core/NkCamera.h"
#include "NKRenderer/Core/NkRenderGraph.h"
#include "NKRenderer/Core/NkTextureLibrary.h"
#include "NKRenderer/Materials/NkMaterialCollection.h"
#include "NKRenderer/Materials/NkMaterialSystem.h"
#include "NKRenderer/Mesh/NkMeshSystem.h"
#include "NKRenderer/Tools/Offscreen/NkOffscreenTarget.h"
#include "NKRenderer/Tools/Render3D/NkRender3D.h"

using namespace nkentseu;
using namespace nkentseu::renderer;

namespace {

	// Les couleurs, relevées à l'oeil sur les photos.
	const NkVec3f kBeige = { 0.80f, 0.70f, 0.48f }, kVert = { 0.45f, 0.47f, 0.16f }, kMarbreBlanc = { 0.75f, 0.75f, 0.76f };
	const NkVec3f kBlanc = { 0.88f, 0.88f, 0.90f }, kNoir = { 0.12f, 0.12f, 0.13f }, kGris = { 0.42f, 0.42f, 0.45f };
	const NkVec3f kBois = { 0.45f, 0.21f, 0.11f }, kCiel = { 0.65f, 0.80f, 0.92f }, kEcran = { 0.05f, 0.08f, 0.20f };
	const NkVec3f kTapis = { 0.05f, 0.30f, 0.16f }, kSol = { 0.20f, 0.20f, 0.22f };

	// La lumière reçue par chaque face, peinte dans la couleur du cube. Tous les pavés sont alignés sur les axes :
	// une face tournée vers le haut reçoit donc la même lumière dans toute la salle.
	const float32 kLumiere[3][2] = { { 0.72f, 0.80f }, { 0.75f, 1.00f }, { 0.62f, 0.90f } }; // x-, x+, y-, y+, z-, z+

	// Ce qu'il faut pour soumettre un pavé.
	struct Pinceau {
		NkRender3D *r3d;
		NkMeshHandle cube;
		NkMatInstHandle materiau;
	};

	// Un cube d'un mètre centré sur l'origine : 6 faces, 4 sommets et 2 triangles par face.
	NkMeshHandle CreerCube(NkMeshSystem *maillages) {
		NkVertex3D sommets[24] = {};
		uint32 indices[36];
		const float32 tours[4][2] = { { -0.5f, -0.5f }, { -0.5f, 0.5f }, { 0.5f, 0.5f }, { 0.5f, -0.5f } };
		for (int32 face = 0; face < 6; ++face) {
			const int32 axe = face / 2, cote = face % 2; // cote : 0 = face négative, 1 = face positive
			// Les deux autres axes, échangés sur la face négative pour que les triangles restent tournés vers l'extérieur.
			const int32 u = (axe + (cote ? 1 : 2)) % 3, v = (axe + (cote ? 2 : 1)) % 3;
			const uint32 gris = (uint32)(kLumiere[axe][cote] * 255.f);
			for (int32 k = 0; k < 4; ++k) {
				float32 p[3], n[3] = { 0.f, 0.f, 0.f };
				p[axe] = cote ? 0.5f : -0.5f;
				p[u] = tours[k][0];
				p[v] = tours[k][1];
				n[axe] = cote ? 1.f : -1.f;
				NkVertex3D &s = sommets[face * 4 + k];
				s.pos = { p[0], p[1], p[2] };
				s.normal = { n[0], n[1], n[2] };
				s.color = 0xFF000000u | (gris << 16) | (gris << 8) | gris; // 4 octets : opaque, puis 3 fois le gris
			}
			const uint32 b = (uint32)face * 4, triangles[6] = { b, b + 1, b + 2, b, b + 2, b + 3 };
			for (int32 k = 0; k < 6; ++k) indices[face * 6 + k] = triangles[k];
		}
		NkMeshDesc md = NkMeshDesc::Simple(renderer::NkVertexLayout::Default3D(), sommets, 24, indices, 36);
		md.bounds = { { -0.5f, -0.5f, -0.5f }, { 0.5f, 0.5f, 0.5f } };
		md.debugName = "cube_eclaire";
		return maillages->Create(md);
	}

	// Un pavé plein. rugosite : 0 = miroir, 1 = mat.
	void Pave(const Pinceau &p, const NkVec3f &centre, const NkVec3f &taille, const NkVec3f &teinte, float32 rugosite = 0.8f) {
		NkDrawCall3D dc;
		dc.mesh = p.cube;
		dc.material = p.materiau;
		dc.transform = NkMat4f::Translate(centre) * NkMat4f::Scale(taille);
		dc.aabb = { centre - taille * 0.5f, centre + taille * 0.5f };
		dc.tint = teinte;
		dc.metallic = 0.f;
		dc.roughness = rugosite;
		p.r3d->Submit(dc);
	}

	// Une partie d'un élément : a et b sont ses deux coins, en fractions de la boîte de l'élément
	// (0, 0, 0) = coin au sol à x et z minimaux, (1, 1, 1) = coin opposé.
	void Partie(const Pinceau &p, const piece::Element &e, const NkVec3f &a, const NkVec3f &b, const NkVec3f &teinte,
				float32 rugosite = 0.8f) {
		const NkVec3f coin = e.centre - e.taille * 0.5f, m = (a + b) * 0.5f, d = b - a;
		Pave(p, { coin.x + m.x * e.taille.x, coin.y + m.y * e.taille.y, coin.z + m.z * e.taille.z },
			 { d.x * e.taille.x, d.y * e.taille.y, d.z * e.taille.z }, teinte, rugosite);
	}

	// Un élément sans épaisseur (mur, porte, fenêtre) reçoit une épaisseur pour être visible.
	piece::Element Epaissir(piece::Element e, float32 epaisseur) {
		if (e.taille.x < epaisseur) e.taille.x = epaisseur;
		if (e.taille.z < epaisseur) e.taille.z = epaisseur;
		return e;
	}

	// Une rangée de fauteuils sans dossier, un tous les 75 cm : pour chacun une assise à 48 cm et deux accoudoirs à 67 cm.
	void Fauteuils(const Pinceau &p, const piece::Element &e) {
		const bool lelongX = e.taille.x > e.taille.z;
		const float32 assise = 0.48f / e.taille.y, pied = 0.15f / e.taille.y;
		const int32 nombre = (int32)((lelongX ? e.taille.x : e.taille.z) / 0.75f + 0.5f); // 1.50 m : 2, 0.74 m : 1
		const float32 pas = 1.f / (float32)nombre;
		for (int32 i = 0; i < nombre; ++i) {
			const float32 d = pas * (float32)i; // le début de ce fauteuil le long de la rangée
			const float32 bords[4] = { d + 0.01f * pas, d + 0.16f * pas, d + 0.84f * pas, d + 0.99f * pas };
			for (int32 k = 0; k < 3; ++k) {
				const bool siege = k == 1;
				const float32 bas = siege ? pied : 0.02f, haut = siege ? assise : 1.f;
				const NkVec3f teinte = siege ? kGris : kNoir;
				if (lelongX) Partie(p, e, { bords[k], bas, 0.f }, { bords[k + 1], haut, 1.f }, teinte, 0.5f);
				else Partie(p, e, { 0.f, bas, bords[k] }, { 1.f, haut, bords[k + 1] }, teinte, 0.5f);
			}
		}
	}

	// Le comptoir : la façade vers le hall (z maximal), deux côtés, une tablette en haut, un plan de travail à 80 cm.
	void Comptoir(const Pinceau &p, const piece::Element &e) {
		const float32 plan = 0.80f / e.taille.y;
		Partie(p, e, { 0.f, 0.f, 0.95f }, { 1.f, 1.f, 1.f }, kBlanc, 0.4f);
		Partie(p, e, { 0.f, 0.f, 0.f }, { 0.025f, 1.f, 0.95f }, kBlanc, 0.4f);
		Partie(p, e, { 0.975f, 0.f, 0.f }, { 1.f, 1.f, 0.95f }, kBlanc, 0.4f);
		Partie(p, e, { 0.025f, 0.97f, 0.65f }, { 0.975f, 1.f, 0.95f }, kBlanc, 0.4f);
		Partie(p, e, { 0.025f, plan - 0.03f, 0.35f }, { 0.975f, plan, 0.95f }, kBlanc, 0.4f);
	}

	// Une étagère et sa console, posée vers le bout gauche quand on regarde la télé : une PS5 debout
	// (39 x 10.4 x 26 cm, taille publiée), ou la PS4 à plat au poste 3 (taille à l'oeil).
	void Etagere(const Pinceau &p, const piece::Element &e) {
		Pave(p, e.centre, e.taille, kNoir, 0.6f);
		const float32 dessus = e.centre.y + e.taille.y * 0.5f;
		if (e.taille.x > e.taille.z)
			Pave(p, { e.centre.x - 0.17f, dessus + 0.195f, e.centre.z }, { 0.104f, 0.39f, 0.26f }, kBlanc, 0.3f);
		else
			Pave(p, { e.centre.x, dessus + 0.025f, e.centre.z }, { 0.26f, 0.05f, 0.28f }, kBlanc, 0.3f);
	}

	// Une cage : 4 poteaux, un cadre en haut, et des barres à mi-hauteur sauf du côté par où on entre.
	// cage : on entre par z minimal. cage_cote : on entre par x maximal, et vers la cage voisine en z maximal.
	void Cage(const Pinceau &p, const piece::Element &e) {
		const float32 x = 0.07f / e.taille.x, y = 0.07f / e.taille.y, z = 0.07f / e.taille.z; // des barres de 7 cm
		for (int32 i = 0; i < 4; ++i) {
			const float32 cx = (i & 1) ? 1.f - x : 0.f, cz = (i & 2) ? 1.f - z : 0.f;
			Partie(p, e, { cx, 0.f, cz }, { cx + x, 1.f, cz + z }, kNoir, 0.5f);
		}
		Partie(p, e, { 0.f, 1.f - y, 0.f }, { 1.f, 1.f, z }, kNoir, 0.5f);
		Partie(p, e, { 0.f, 1.f - y, 1.f - z }, { 1.f, 1.f, 1.f }, kNoir, 0.5f);
		Partie(p, e, { 0.f, 1.f - y, 0.f }, { x, 1.f, 1.f }, kNoir, 0.5f);
		Partie(p, e, { 1.f - x, 1.f - y, 0.f }, { 1.f, 1.f, 1.f }, kNoir, 0.5f);
		Partie(p, e, { 0.f, 0.5f, 0.f }, { x, 0.5f + y, 1.f }, kNoir, 0.5f);
		if (e.type == "cage") {
			Partie(p, e, { 1.f - x, 0.5f, 0.f }, { 1.f, 0.5f + y, 1.f }, kNoir, 0.5f);
			Partie(p, e, { 0.f, 0.5f, 1.f - z }, { 1.f, 0.5f + y, 1.f }, kNoir, 0.5f);
		} else {
			Partie(p, e, { 0.f, 0.5f, 0.f }, { 1.f, 0.5f + y, z }, kNoir, 0.5f);
		}
	}

	// Un montant de l'arche : un socle noir, deux poteaux blancs et des étagères entre eux.
	void Montant(const Pinceau &p, const piece::Element &e) {
		Partie(p, e, { 0.f, 0.f, 0.f }, { 1.f, 0.12f, 1.f }, kNoir, 0.3f);
		Partie(p, e, { 0.f, 0.12f, 0.f }, { 0.25f, 1.f, 1.f }, kBlanc);
		Partie(p, e, { 0.75f, 0.12f, 0.f }, { 1.f, 1.f, 1.f }, kBlanc);
		for (int32 i = 1; i <= 5; ++i) {
			const float32 y = 0.12f + 0.14f * (float32)i;
			Partie(p, e, { 0.25f, y, 0.f }, { 0.75f, y + 0.03f, 1.f }, kBlanc);
		}
	}

	NkVec3f CouleurMur(const NkString &nom) {
		if (nom.StartsWith("mur_comptoir") || nom.StartsWith("mur_hall")) return kVert;
		if (nom.StartsWith("mur_petite") || nom.StartsWith("mur_fond")) return kMarbreBlanc;
		return kBeige;
	}

	void Dessiner(const Pinceau &p, const piece::Element &e) {
		if (e.type == "mur") Pave(p, e.centre, Epaissir(e, 0.01f).taille, CouleurMur(e.nom), 0.9f);
		else if (e.type == "montant") Montant(p, e);
		else if (e.type == "porte") Pave(p, e.centre, Epaissir(e, 0.05f).taille, kBois, 0.4f);
		else if (e.type == "fenetre") {
			const piece::Element cadre = Epaissir(e, 0.04f), vitre = Epaissir(e, 0.05f);
			Pave(p, cadre.centre, cadre.taille, kBlanc);
			const bool lelongX = e.taille.x > e.taille.z;
			if (lelongX) Partie(p, vitre, { 0.05f, 0.05f, 0.f }, { 0.95f, 0.95f, 1.f }, kCiel, 0.2f);
			else Partie(p, vitre, { 0.f, 0.05f, 0.05f }, { 1.f, 0.95f, 0.95f }, kCiel, 0.2f);
		} else if (e.type == "tele") {
			Pave(p, e.centre, e.taille, kNoir, 0.3f);
			// L'écran, un peu plus petit que le cadre et 2 mm devant lui.
			const bool lelongX = e.taille.x > e.taille.z;
			Pave(p, e.centre, lelongX ? NkVec3f(e.taille.x - 0.03f, e.taille.y - 0.03f, e.taille.z + 0.004f)
									  : NkVec3f(e.taille.x + 0.004f, e.taille.y - 0.03f, e.taille.z - 0.03f), kEcran, 0.15f);
		} else if (e.type == "etagere") Etagere(p, e);
		else if (e.type == "fauteuil") Fauteuils(p, e);
		else if (e.type == "cage" || e.type == "cage_cote") Cage(p, e);
		else if (e.nom == "comptoir") Comptoir(p, e);
		else Pave(p, e.centre, e.taille, kTapis);
	}

} // namespace

namespace piece {

	bool CreerOeil(NkIDevice *device, NkRenderer *rEcran, uint32 largeur, uint32 hauteur, const char *nom, bool pbr,
				   Oeil &oeil) {
		NkOffscreenDesc od;
		od.width = largeur;
		od.height = hauteur;
		od.hasDepth = true;
		od.hdr = false;
		od.colorFmt = NkGPUFormat::NK_RGBA8_UNORM;
		od.readable = true;
		od.name = nom;
		oeil.image = rEcran->CreateOffscreen(od);
		if (oeil.image == nullptr) return false;

		NkRendererConfig cfg = NkRendererConfig::ForGame(device->GetApi(), largeur, hauteur);
		// Seulement ce qui sert : la 3D, le lissage des bords (FXAA, dans le post-traitement) et le rendu dans une image.
		cfg.subsystems = NK_SS_RENDER3D | NK_SS_POST_PROCESS | NK_SS_OFFSCREEN;
		cfg.shadow.enabled = false;
		cfg.postProcess.ssao = false;
		cfg.postProcess.bloom = false;
		cfg.postProcess.toneMapping = false; // les couleurs sortent telles que je les ai choisies
		cfg.postProcess.gamma = 1.f;
		oeil.moteur = NkRenderer::Create(device, cfg);
		if (oeil.moteur == nullptr || !oeil.moteur->Initialize()) return false;
		oeil.moteur->SetFinalColorTarget(rEcran->GetTextures()->GetRHIHandle(oeil.image->GetColorResult()));
		oeil.moteur->SetRenderSizeOverride(largeur, hauteur);
		oeil.cube = CreerCube(oeil.moteur->GetMeshSystem());
		if (!pbr) {
			NkMaterialSystem *materiaux = oeil.moteur->GetMaterials();
			oeil.materiau = materiaux->CreateInstance(materiaux->DefaultUnlit())->GetHandle();
		}
		return true;
	}

	void DessinerSalle(Oeil &oeil, NkICommandBuffer *cmd, const xr::NkXrView &vue, const NkVector<Element> &salle) {
		NkRender3D *r3d = oeil.moteur->GetRender3D();
		// Ce que BeginFrame ferait si ce moteur possédait la fenêtre : on le rejoue.
		oeil.moteur->FlushGraphRebuilds();
		r3d->ResetFrame();
		if (auto *mc = oeil.moteur->GetMaterialCollection()) mc->Upload();

		// La caméra est l'oeil : même position, même orientation, même champ de vision que la vue NKXR.
		NkCamera3DData cd;
		cd.position = vue.position;
		cd.target = vue.position + vue.orientation * NkVec3f(0.f, 0.f, -1.f);
		cd.up = vue.orientation * NkVec3f(0.f, 1.f, 0.f);
		cd.nearPlane = 0.05f;
		cd.farPlane = 50.f;
		NkSceneContext scene;
		scene.camera = NkCamera3D(cd);
		scene.camera.SetFovAsym(vue.fov.angleLeft, vue.fov.angleRight, vue.fov.angleUp, vue.fov.angleDown);

		// Sert seulement avec --pbr : le matériau Unlit ne regarde pas les lampes.
		NkLightDesc soleil;
		soleil.type = NkLightType::NK_DIRECTIONAL;
		soleil.direction = { -0.4f, -1.f, -0.6f };
		soleil.color = { 1.f, 0.96f, 0.88f };
		soleil.intensity = 2.f;
		soleil.castShadow = false;
		scene.lights.PushBack(soleil);
		r3d->SetIBLStrength(0.3f);

		r3d->BeginScene(scene);
		const Pinceau p = { r3d, oeil.cube, oeil.materiau };
		Pave(p, { -7.08f, -0.01f, 0.85f }, { 14.2f, 0.02f, 9.4f }, kSol, 0.25f);
		Pave(p, { -7.08f, 2.51f, 0.85f }, { 14.2f, 0.02f, 9.4f }, kBlanc, 0.9f);
		for (usize i = 0; i < salle.Size(); ++i) Dessiner(p, salle[i]);
		if (auto *graphe = oeil.moteur->GetRenderGraph()) graphe->Execute(cmd);
	}

} // namespace piece
