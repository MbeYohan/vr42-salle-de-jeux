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
	const NkVec3f kEcranAllume = { 0.30f, 0.55f, 1.00f };
	const NkVec3f kTapis = { 0.05f, 0.30f, 0.16f }, kSol = { 0.20f, 0.20f, 0.22f };
	const NkVec3f kCarton = { 0.55f, 0.40f, 0.26f }, kCoque = { 0.40f, 0.45f, 0.36f };
	// Les repères de la saisie : le pointeur ou une place vide, l'objet visé, une pose permise, une pose refusée.
	const NkVec3f kRepere = { 0.10f, 0.50f, 1.00f }, kVise = { 1.00f, 0.80f, 0.10f }, 
				  kPermis = { 0.15f, 0.80f, 0.25f }, kRefuse = { 0.90f, 0.15f, 0.10f };

	// La lumière reçue par chaque face, peinte dans la couleur du cube. Tous les pavés sont alignés sur les axes :
	// une face tournée vers le haut reçoit donc la même lumière dans toute la salle.
	const float32 kLumiere[3][2] = { { 0.72f, 0.80f }, { 0.75f, 1.00f }, { 0.62f, 0.90f } }; // x-, x+, y-, y+, z-, z+

	// Ce qu'il faut pour soumettre un pavé, ou une des deux formes rondes.
	struct Pinceau {
		NkRender3D *r3d;
		NkMeshHandle cube;
		NkMatInstHandle materiau;
		NkMeshHandle coque;
		NkMeshHandle pied;
		NkMeshHandle galette;
		NkMeshHandle anneau;
		NkMeshHandle membre;
		NkMeshHandle boule;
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

	// Un point du profil d'une forme ronde : sa distance à l'axe, sa hauteur, et une clarté de 0 à 1.
	struct PointProfil {
		float32 rayon, hauteur, clarte;
	};

	// Une forme ronde : le profil tourne autour de l'axe vertical, comme sur un tour de potier. Entre deux points du
	// profil, une bande de 32 rectangles. Un profil qui monte donne une face vue de dehors, un profil qui descend une
	// face vue de dedans.
	NkMeshHandle CreerForme(NkMeshSystem *maillages, const NkVector<PointProfil> &profil, const char *nom) {
		const uint32 kTours = 32;
		NkVector<NkVertex3D> sommets;
		NkVector<uint32> indices;
		for (usize i = 0; i + 1 < profil.Size(); ++i) {
			const PointProfil bouts[2] = { profil[i], profil[i + 1] };
			const float32 dr = bouts[1].rayon - bouts[0].rayon, dh = bouts[1].hauteur - bouts[0].hauteur;
			const float32 l = math::NkSqrt(dr * dr + dh * dh);
			const uint32 debut = (uint32)sommets.Size();
			for (uint32 j = 0; j <= kTours; ++j) {
				const float32 angle = 2.f * math::NK_PI_F * (float32)j / kTours;
				const float32 c = math::NkCos(angle), s = math::NkSin(angle);
				const float32 n[3] = { dh / l * c, -dr / l, dh / l * s }; // perpendiculaire à la bande
				// La lumière des 6 faces du cube, mélangée selon la direction : une face droite reçoit la même que lui.
				float32 lumiere = 0.f;
				for (int32 axe = 0; axe < 3; ++axe) lumiere += n[axe] * n[axe] * kLumiere[axe][n[axe] > 0.f ? 1 : 0];
				for (int32 k = 0; k < 2; ++k) {
					NkVertex3D v = {};
					v.pos = { bouts[k].rayon * c, bouts[k].hauteur, bouts[k].rayon * s };
					v.normal = { n[0], n[1], n[2] };
					const uint32 gris = (uint32)(lumiere * bouts[k].clarte * 255.f);
					v.color = 0xFF000000u | (gris << 16) | (gris << 8) | gris;
					sommets.PushBack(v);
				}
			}
			for (uint32 j = 0; j < kTours; ++j) {
				const uint32 b = debut + 2 * j, triangles[6] = { b, b + 2, b + 3, b, b + 3, b + 1 };
				for (int32 k = 0; k < 6; ++k) indices.PushBack(triangles[k]);
			}
		}
		NkMeshDesc md = NkMeshDesc::Simple(renderer::NkVertexLayout::Default3D(), sommets.Data(), (uint32)sommets.Size(),
										   indices.Data(), (uint32)indices.Size());
		md.bounds = { { -0.5f, -0.5f, -0.5f }, { 0.5f, 0.5f, 0.5f } };
		md.debugName = nom;
		return maillages->Create(md);
	}

	// La coque du simulateur de montagnes russes : une demi-sphère de rayon 0.5, l'ouverture à la hauteur 0.
	// Le profil monte dehors (foncé), passe le bord (clair) et redescend dedans (très foncé).
	NkMeshHandle CreerCoque(NkMeshSystem *maillages) {
		NkVector<PointProfil> profil;
		const int32 kPas = 8;
		for (int32 i = 0; i <= kPas; ++i) {
			const float32 a = 0.5f * math::NK_PI_F * (float32)i / kPas;
			profil.PushBack({ 0.5f * math::NkSin(a), -0.5f * math::NkCos(a), 0.45f });
		}
		profil.PushBack({ 0.5f, 0.f, 1.f });
		profil.PushBack({ 0.46f, 0.f, 1.f });
		for (int32 i = kPas; i >= 0; --i) {
			const float32 a = 0.5f * math::NK_PI_F * (float32)i / kPas;
			profil.PushBack({ 0.46f * math::NkSin(a), -0.46f * math::NkCos(a), 0.22f });
		}
		return CreerForme(maillages, profil, "coque");
	}

	// Son pied, de hauteur 1, centré : large au sol, resserré sous la coque.
	NkMeshHandle CreerPied(NkMeshSystem *maillages) {
		NkVector<PointProfil> profil;
		profil.PushBack({ 0.48f, -0.5f, 1.f });
		profil.PushBack({ 0.50f, -0.35f, 1.f });
		profil.PushBack({ 0.44f, -0.05f, 1.f });
		profil.PushBack({ 0.40f, 0.5f, 1.f });
		return CreerForme(maillages, profil, "pied");
	}

	// Un disque épais, au bord du dessus adouci. Le profil part de l'axe et y revient : la forme est fermée.
	NkMeshHandle CreerGalette(NkMeshSystem *maillages) {
		NkVector<PointProfil> profil;
		profil.PushBack({ 0.f, -0.5f, 1.f });
		profil.PushBack({ 0.5f, -0.5f, 1.f });
		profil.PushBack({ 0.5f, 0.2f, 1.f });
		profil.PushBack({ 0.42f, 0.5f, 1.f });
		profil.PushBack({ 0.f, 0.5f, 1.f });
		return CreerForme(maillages, profil, "galette");
	}

	// Un anneau : le profil est lui-même un cercle, qui ne touche pas l'axe. Il monte dehors et redescend dedans.
	NkMeshHandle CreerAnneau(NkMeshSystem *maillages) {
		NkVector<PointProfil> profil;
		const int32 kPas = 8;
		for (int32 i = 0; i <= kPas; ++i) {
			const float32 a = 2.f * math::NK_PI_F * (float32)i / kPas;
			profil.PushBack({ 0.44f + 0.06f * math::NkCos(a), 0.5f * math::NkSin(a), 1.f });
		}
		return CreerForme(maillages, profil, "anneau");
	}

	// Une forme de hauteur 1 et de rayon 0.5, aux deux bouts arrondis. bout est la part de la hauteur que prend chaque
	// arrondi : 0.5 donne une boule, moins donne un bras ou une jambe.
	NkMeshHandle CreerArrondi(NkMeshSystem *maillages, float32 bout, const char *nom) {
		NkVector<PointProfil> profil;
		const int32 kPas = 6;
		for (int32 cote = -1; cote <= 1; cote += 2) { // le bout du bas, puis celui du haut
			for (int32 i = 0; i <= kPas; ++i) {
				if (cote > 0 && i == 0 && bout == 0.5f) continue; // sur une boule, les deux arrondis se touchent
				const float32 a = 0.5f * math::NK_PI_F * (float32)(cote < 0 ? kPas - i : i) / kPas;
				profil.PushBack({ 0.5f * math::NkCos(a), (float32)cote * (0.5f - bout + bout * math::NkSin(a)), 1.f });
			}
		}
		return CreerForme(maillages, profil, nom);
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

	// Un pavé incliné : la rotation passe entre la mise à la taille et la mise en place. Son aabb (la boîte alignée sur
	// les axes que le moteur teste pour savoir si l'objet est visible) doit le contenir quel que soit l'angle.
	void PaveIncline(const Pinceau &p, const NkVec3f &centre, const NkVec3f &taille, const NkMat4f &rotation, const NkVec3f &teinte) {
		NkDrawCall3D dc;
		dc.mesh = p.cube;
		dc.material = p.materiau;
		dc.transform = NkMat4f::Translate(centre) * rotation * NkMat4f::Scale(taille);
		const float32 rayon = 0.5f * math::NkSqrt(taille.x * taille.x + taille.y * taille.y + taille.z * taille.z);
		dc.aabb = { centre - NkVec3f(rayon, rayon, rayon), centre + NkVec3f(rayon, rayon, rayon) };
		dc.tint = teinte;
		dc.metallic = 0.f;
		dc.roughness = 0.8f;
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

	// Un meuble creux : les pavés que donne piece::Morceaux. Une étagère noire porte une console blanche.
	void Creux(const Pinceau &p, const piece::Element &e) {
		NkVector<piece::Element> morceaux;
		piece::Morceaux(e, morceaux);
		for (usize i = 0; i < morceaux.Size(); ++i)
			Pave(p, morceaux[i].centre, morceaux[i].taille, e.type == "etagere" && i == 0 ? kNoir : kBlanc, 0.4f);
	}

	// Une manette PS5 : le corps blanc, le milieu noir, deux poignées vers z maximal et deux manches. Elle tourne
	// autour de son centre quand la main la tient.
	void Manette(const Pinceau &p, const piece::Element &e) {
		const NkMat4f rotation = NkMat4f::RotationY(NkAngle::FromRad(e.lacet));
		const auto morceau = [&](const NkVec3f &place, const NkVec3f &taille, const NkVec3f &teinte) {
			PaveIncline(p, e.centre + rotation.TransformVector(place), taille, rotation, teinte);
		};
		const NkVec3f corps = e.vise ? kVise : kBlanc;
		morceau({ 0.f, -0.003f, -0.018f }, { 0.160f, 0.040f, 0.070f }, corps);
		morceau({ -0.060f, -0.013f, 0.032f }, { 0.036f, 0.040f, 0.042f }, corps);
		morceau({ 0.060f, -0.013f, 0.032f }, { 0.036f, 0.040f, 0.042f }, corps);
		morceau({ 0.f, 0.f, 0.f }, { 0.080f, 0.038f, 0.040f }, kNoir);
		morceau({ -0.025f, 0.026f, 0.006f }, { 0.018f, 0.014f, 0.018f }, kNoir);
		morceau({ 0.025f, 0.026f, 0.006f }, { 0.018f, 0.014f, 0.018f }, kNoir);
	}

	// Le support mural d'une télécommande : un dos contre le mur et une poche en bas, bleus tant qu'il est vide.
	void Support(const Pinceau &p, const piece::Element &e) {
		const NkVec3f teinte = e.type == "support_vide" ? kRepere : kGris;
		Partie(p, e, { -0.15f, -0.05f, 0.f }, { 1.15f, 0.8f, 0.1f }, teinte);
		Partie(p, e, { -0.15f, -0.05f, 0.1f }, { 1.15f, 0.3f, 1.3f }, teinte);
	}

	// Une télécommande : le corps, le bouton rouge au bout qui vise (z minimal) et le rond au milieu. Celle des
	// climatiseurs est blanche, et debout contre le mur tant que personne ne l'a prise.
	void Telecommande(const Pinceau &p, const piece::Element &e) {
		const bool debout = e.taille.y > e.taille.z;
		const NkVec3f taille = debout ? NkVec3f(e.taille.x, e.taille.z, e.taille.y) : e.taille;
		const NkMat4f rotation = debout ? NkMat4f::RotationX(NkAngle::FromDeg(90.f)) : NkMat4f::RotationY(NkAngle::FromRad(e.lacet));
		const float32 dessus = taille.y * 0.5f, bout = taille.z * 0.5f - 0.012f;
		PaveIncline(p, e.centre, taille, rotation, e.vise ? kVise : e.nom == "telecommande_clim" ? kBlanc : kNoir);
		PaveIncline(p, e.centre + rotation.TransformVector({ -0.012f, dessus, -bout }), { 0.009f, 0.004f, 0.009f }, rotation, kRefuse);
		PaveIncline(p, e.centre + rotation.TransformVector({ 0.f, dessus, -0.010f }), { 0.022f, 0.004f, 0.022f }, rotation, kGris);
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

	// Comme Partie, pour un élément posé le long de x ou de z : u suit sa longueur, v sa hauteur, w son épaisseur.
	void PartieLongue(const Pinceau &p, const piece::Element &e, float32 u0, float32 u1, float32 v0, float32 v1, float32 w0,
					  float32 w1, const NkVec3f &teinte) {
		if (e.taille.x > e.taille.z) Partie(p, e, { u0, v0, w0 }, { u1, v1, w1 }, teinte);
		else Partie(p, e, { w0, v0, u0 }, { w1, v1, u1 }, teinte);
	}

	// Un montant d'arche : un socle noir, deux poteaux blancs et des étagères entre eux.
	void Montant(const Pinceau &p, const piece::Element &e) {
		PartieLongue(p, e, 0.f, 1.f, 0.f, 0.12f, 0.f, 1.f, kNoir);
		PartieLongue(p, e, 0.f, 0.25f, 0.12f, 1.f, 0.f, 1.f, kBlanc);
		PartieLongue(p, e, 0.75f, 1.f, 0.12f, 1.f, 0.f, 1.f, kBlanc);
		for (int32 i = 1; i <= 5; ++i) {
			const float32 v = 0.12f + 0.14f * (float32)i;
			PartieLongue(p, e, 0.25f, 0.75f, v, v + 0.03f, 0.f, 1.f, kBlanc);
		}
	}

	// Le haut d'une arche. La boîte va du départ de la courbe au plafond, le vide sous la courbe est une demi-ellipse.
	// Elle est découpée en 32 morceaux d'angle égal : pour chacun, le mur au-dessus de la courbe, en marche d'escalier,
	// et une barre blanche inclinée le long de la courbe, qui cache la marche.
	void Arche(const Pinceau &p, const piece::Element &e) {
		const NkVec3f teinte = e.nom.StartsWith("mur_hall") ? kVert : kBlanc;
		const bool lelongX = e.taille.x > e.taille.z;
		const float32 longueur = lelongX ? e.taille.x : e.taille.z, epaisseur = lelongX ? e.taille.z : e.taille.x;
		const NkVec3f coin = e.centre - e.taille * 0.5f;
		const int32 kMorceaux = 32;
		const float32 kLarge = 0.12f; // largeur du cadre blanc

		// Sous le départ de la courbe, le cadre descend droit jusqu'au socle, à 30 cm du sol.
		const float32 socle = (0.30f - coin.y) / e.taille.y, k = kLarge / longueur, w = 0.02f / epaisseur;
		if (socle < 0.f) {
			PartieLongue(p, e, -k, 0.f, socle, 0.f, -w, 1.f + w, kBlanc);
			PartieLongue(p, e, 1.f, 1.f + k, socle, 0.f, -w, 1.f + w, kBlanc);
		}
		NkVector<piece::Element> mur;
		piece::Morceaux(e, mur);
		for (usize i = 0; i < mur.Size(); ++i) Pave(p, mur[i].centre, mur[i].taille, teinte);
		for (int32 i = 0; i < kMorceaux; ++i) {
			const float32 t0 = math::NK_PI_F * (float32)i / kMorceaux, t1 = math::NK_PI_F * (float32)(i + 1) / kMorceaux;
			const float32 u0 = 0.5f - 0.5f * math::NkCos(t0), u1 = 0.5f - 0.5f * math::NkCos(t1); // le long de l'arche, 0 à 1
			const float32 v0 = 0.94f * math::NkSin(t0), v1 = 0.94f * math::NkSin(t1);			  // la hauteur de la courbe
			const float32 dl = (u1 - u0) * longueur, dh = (v1 - v0) * e.taille.y, l = math::NkSqrt(dl * dl + dh * dh);
			// Le milieu du morceau, reculé d'un demi-cadre vers le mur : le bord du cadre est alors sur la courbe.
			const float32 le = (u0 + u1) * 0.5f * longueur - dh / l * kLarge * 0.5f;
			const float32 ha = (v0 + v1) * 0.5f * e.taille.y + dl / l * kLarge * 0.5f;
			const float32 angle = math::NkAtan2(dh, dl);
			// 2 cm de plus en longueur pour fermer les joints, 4 cm de plus en épaisseur pour dépasser du mur.
			if (lelongX)
				PaveIncline(p, { coin.x + le, coin.y + ha, e.centre.z }, { l + 0.02f, kLarge, epaisseur + 0.04f },
							NkMat4f::RotationZ(NkAngle::FromRad(angle)), kBlanc);
			else
				PaveIncline(p, { e.centre.x, coin.y + ha, coin.z + le }, { epaisseur + 0.04f, kLarge, l + 0.02f },
							NkMat4f::RotationX(NkAngle::FromRad(-angle)), kBlanc);
		}
	}

	// Le muret de l'arche PlayStation : un socle noir de 41 cm, puis blanc.
	void Muret(const Pinceau &p, const piece::Element &e) {
		PartieLongue(p, e, 0.f, 1.f, 0.f, 0.41f / e.taille.y, 0.f, 1.f, kNoir);
		PartieLongue(p, e, 0.f, 0.97f, 0.41f / e.taille.y, 1.f, 0.1f, 0.9f, kBlanc);
	}

	// Un siège de conduite tourné vers z maximal : un socle, une assise à 30 cm et un dossier.
	void Siege(const Pinceau &p, const piece::Element &e) {
		const float32 assise = 0.30f / e.taille.y;
		Partie(p, e, { 0.15f, 0.f, 0.f }, { 0.85f, 0.4f * assise, 0.8f }, kGris);
		Partie(p, e, { 0.f, 0.4f * assise, 0.f }, { 1.f, assise, 0.6f }, kNoir);
		Partie(p, e, { 0.05f, assise, 0.f }, { 0.95f, 1.f, 0.15f }, kNoir);
	}

	// Un climatiseur : un corps blanc et, dessous, la grille par où l'air sort, noire à l'arrêt, bleue en marche.
	void Climatiseur(const Pinceau &p, const piece::Element &e) {
		Partie(p, e, { 0.f, 0.12f, 0.f }, { 1.f, 1.f, 1.f }, e.vise ? kVise : kBlanc, 0.4f);
		Partie(p, e, { 0.1f, 0.f, 0.04f }, { 0.9f, 0.12f, 0.96f }, piece::EstAllume(e) ? kEcranAllume : kNoir);
	}

	// Un casque VR posé au sol, la visière vers le mur (z minimal) : la visière, la mousse, deux branches et l'arrière.
	void Casque(const Pinceau &p, const piece::Element &e) {
		Partie(p, e, { 0.f, 0.f, 0.f }, { 1.f, 0.85f, 0.38f }, kBlanc, 0.4f);
		Partie(p, e, { 0.08f, 0.08f, 0.38f }, { 0.92f, 0.77f, 0.5f }, kNoir);
		Partie(p, e, { 0.f, 0.3f, 0.38f }, { 0.07f, 0.55f, 0.92f }, kBlanc);
		Partie(p, e, { 0.93f, 0.3f, 0.38f }, { 1.f, 0.55f, 0.92f }, kBlanc);
		Partie(p, e, { 0.f, 0.2f, 0.92f }, { 1.f, 0.65f, 1.f }, kBlanc);
	}

	// La boîte ouverte du 5e casque : un fond, 4 côtés en carton, et le couvercle blanc couché du côté de x minimal.
	void Boite(const Pinceau &p, const piece::Element &e) {
		Partie(p, e, { 0.f, 0.f, 0.f }, { 1.f, 0.1f, 1.f }, kCarton);
		Partie(p, e, { 0.f, 0.1f, 0.f }, { 0.04f, 1.f, 1.f }, kCarton);
		Partie(p, e, { 0.96f, 0.1f, 0.f }, { 1.f, 1.f, 1.f }, kCarton);
		Partie(p, e, { 0.04f, 0.1f, 0.f }, { 0.96f, 1.f, 0.04f }, kCarton);
		Partie(p, e, { 0.04f, 0.1f, 0.96f }, { 0.96f, 1.f, 1.f }, kCarton);
		Partie(p, e, { -0.95f, 0.f, 0.f }, { -0.02f, 0.1f, 1.f }, kBlanc);
	}

	// Un simulateur de montagnes russes : un pied rond, et une coque ronde avec un dossier et un appui-tête.
	// La coque bouge sur son pied : inclinaison > 0, penchée vers l'avant. lacet la fait tourner autour de la verticale.
	// Sans rotation, l'appui-tête est du côté de x maximal : on s'assoit tourné vers x minimal.
	void Manege(const Pinceau &p, const piece::Element &e, float32 inclinaison, float32 lacet) {
		const NkVec3f sol = e.centre - NkVec3f(0.f, e.taille.y * 0.5f, 0.f), centre = sol + NkVec3f(0.f, 0.60f, 0.f);
		// Le dossier et l'appui-tête sont placés par rapport à la coque, puis tournent avec elle.
		const NkMat4f rotation = NkMat4f::RotationY(NkAngle::FromDeg(lacet)) * NkMat4f::RotationZ(NkAngle::FromDeg(inclinaison));
		// Les deux formes rondes se dessinent comme un pavé, avec un autre maillage à la place du cube.
		Pinceau rond = p;
		rond.cube = p.pied;
		PaveIncline(rond, sol + NkVec3f(0.f, 0.17f, 0.f), { 0.82f, 0.34f, 0.82f }, NkMat4f::Identity(), kNoir);
		rond.cube = p.coque;
		PaveIncline(rond, centre, { e.taille.x, 0.80f, e.taille.z }, rotation, kCoque);
		PaveIncline(p, centre + rotation.TransformVector({ 0.19f, -0.06f, 0.f }), { 0.06f, 0.48f, 0.36f },
					rotation * NkMat4f::RotationZ(NkAngle::FromDeg(-56.f)), kNoir);
		PaveIncline(p, centre + rotation.TransformVector({ 0.37f, 0.14f, 0.f }), { 0.05f, 0.46f, 0.10f }, rotation, kNoir);
		PaveIncline(p, centre + rotation.TransformVector({ 0.33f, 0.38f, 0.f }), { 0.20f, 0.10f, 0.28f }, rotation, kNoir);
	}

	// Un volant sur son pied : le montant est au bord loin du siège (z maximal), le volant penche vers le conducteur.
	void Volant(const Pinceau &p, const piece::Element &e) {
		Partie(p, e, { 0.f, 0.f, 0.55f }, { 1.f, 0.06f, 1.f }, kGris); // le pédalier
		Partie(p, e, { 0.42f, 0.f, 0.85f }, { 0.58f, 0.80f, 1.f }, kGris);
		Partie(p, e, { 0.25f, 0.70f, 0.40f }, { 0.75f, 0.84f, 1.f }, kNoir); // le boîtier du moteur
		const NkVec3f centre = e.centre + NkVec3f(0.f, e.taille.y * 0.5f - 0.14f, -e.taille.z * 0.5f + 0.08f);
		const NkMat4f rotation = NkMat4f::RotationX(NkAngle::FromDeg(-65.f));
		Pinceau rond = p;
		rond.cube = p.anneau;
		PaveIncline(rond, centre, { 0.30f, 0.035f, 0.30f }, rotation, kNoir);
		PaveIncline(p, centre, { 0.26f, 0.02f, 0.05f }, rotation, kGris);
		PaveIncline(p, centre + rotation.TransformVector({ 0.f, 0.f, 0.065f }), { 0.05f, 0.02f, 0.13f }, rotation, kGris);
	}

	// Un tabouret de bar : une assise ronde, une tige et un pied rond en métal.
	void Tabouret(const Pinceau &p, const piece::Element &e) {
		const NkVec3f sol = e.centre - NkVec3f(0.f, e.taille.y * 0.5f, 0.f);
		Pinceau rond = p;
		rond.cube = p.galette;
		PaveIncline(rond, sol + NkVec3f(0.f, 0.015f, 0.f), { e.taille.x, 0.03f, e.taille.z }, NkMat4f::Identity(), kGris);
		PaveIncline(rond, sol + NkVec3f(0.f, e.taille.y - 0.05f, 0.f), { e.taille.x, 0.10f, e.taille.z }, NkMat4f::Identity(), kNoir);
		rond.cube = p.pied;
		PaveIncline(rond, e.centre, { 0.06f, e.taille.y - 0.06f, 0.06f }, NkMat4f::Identity(), kGris);
	}

	// Ce qui distingue un client d'un autre. Aucune couleur des repères (jaune, vert, rouge, bleu vif) : un habit ne
	// doit pas ressembler à un signal.
	struct Tenue {
		const char *nom; // celui de data/joueurs.txt
		NkVec3f peau, haut, bas, chaussures;
		bool casquette, telephone;
	};
	const Tenue kTenues[4] = {
		{ "joueur_poste3_1", { 0.36f, 0.22f, 0.14f }, { 0.45f, 0.12f, 0.18f }, { 0.13f, 0.17f, 0.28f }, kBlanc, false, false },
		{ "joueur_poste3_2", { 0.46f, 0.29f, 0.19f }, { 0.80f, 0.74f, 0.64f }, kNoir, kGris, true, false },
		{ "joueur_hall_1", { 0.42f, 0.26f, 0.17f }, { 0.36f, 0.24f, 0.48f }, { 0.13f, 0.17f, 0.28f }, kBlanc, false, true },
		{ "joueur_hall_2", { 0.33f, 0.20f, 0.13f }, { 0.34f, 0.42f, 0.52f }, { 0.44f, 0.38f, 0.28f }, kNoir, false, false },
	};

	// Un client assis. Il regarde vers x ou z maximal, le long du grand côté de sa boîte. Son corps est décrit par ses
	// articulations, en mètres : u du dos vers les pieds, v du sol vers la tête, w du milieu vers sa droite.
	// Il est dessiné pour une boîte de 0.70 sur 1.30 sur 0.45 et ne doit pas en sortir : c'est elle qui arrête le joueur.
	void Joueur(const Pinceau &p, const piece::Element &e) {
		const Tenue *t = &kTenues[0];
		for (const Tenue &tenue : kTenues)
			if (e.nom == tenue.nom) t = &tenue;
		const bool versX = e.taille.x > e.taille.z;
		const NkVec3f haut = { 0.f, 1.f, 0.f }, avant = versX ? NkVec3f(1.f, 0.f, 0.f) : NkVec3f(0.f, 0.f, 1.f);
		const NkVec3f droite = avant.Cross(haut);
		const NkVec3f dos = e.centre - haut * (e.taille.y * 0.5f) - avant * (0.5f * (versX ? e.taille.x : e.taille.z));
		const auto point = [&](float32 u, float32 v, float32 w) { return dos + avant * u + haut * v + droite * w; };
		Pinceau rond = p;
		// Une partie droite et ronde : u, v, w sont son centre, puis viennent ses tailles dans les mêmes directions.
		const auto partie = [&](NkMeshHandle forme, const NkVec3f &c, const NkVec3f &taille, const NkVec3f &teinte) {
			rond.cube = forme;
			Pave(rond, point(c.x, c.y, c.z), versX ? taille : NkVec3f(taille.z, taille.y, taille.x), teinte);
		};
		// Un membre va d'une articulation à l'autre. L'axe y de la forme suit l'os, l'axe z regarde vers le haut ou vers
		// l'avant : c'est la face la plus éclairée.
		const auto membre = [&](const NkVec3f &a, const NkVec3f &b, float32 epaisseur, const NkVec3f &teinte) {
			const NkVec3f debut = point(a.x, a.y, a.z), fin = point(b.x, b.y, b.z), os = fin - debut;
			const NkVec3f y = os.Normalized(), x = (droite - y * droite.Dot(y)).Normalized();
			rond.cube = p.membre;
			PaveIncline(rond, (debut + fin) * 0.5f, { epaisseur, os.Len() + epaisseur, epaisseur }, NkMat4f(x, y, x.Cross(y)), teinte);
		};

		partie(p.membre, { 0.16f, 0.56f, 0.f }, { 0.22f, 0.17f, 0.33f }, t->bas);	// le bassin
		partie(p.membre, { 0.155f, 0.79f, 0.f }, { 0.21f, 0.48f, 0.35f }, t->haut); // le tronc
		membre({ 0.165f, 1.f, 0.f }, { 0.175f, 1.08f, 0.f }, 0.09f, t->peau);		// le cou
		partie(p.boule, { 0.19f, 1.17f, 0.f }, { 0.19f, 0.24f, 0.16f }, t->peau);
		partie(p.boule, { 0.170f, 1.205f, 0.f }, { 0.19f, 0.19f, 0.180f }, t->casquette ? t->bas : kNoir); // cheveux ou casquette
		if (t->casquette) partie(p.boule, { 0.27f, 1.225f, 0.f }, { 0.17f, 0.03f, 0.15f }, t->bas); // sa visière

		for (float32 w : { -1.f, 1.f }) { // le côté gauche, puis le droit
			partie(p.boule, { 0.275f, 1.175f, 0.030f * w }, { 0.014f, 0.016f, 0.018f }, kNoir); // l'oeil
			membre({ 0.16f, 0.555f, 0.085f * w }, { 0.615f, 0.545f, 0.105f * w }, 0.14f, t->bas);
			membre({ 0.615f, 0.51f, 0.105f * w }, { 0.60f, 0.10f, 0.105f * w }, 0.105f, t->bas);
			membre({ 0.52f, 0.045f, 0.10f * w }, { 0.65f, 0.045f, 0.115f * w }, 0.09f, t->chaussures);

			// La main droite tient un téléphone devant le visage, sinon les mains sont posées sur les cuisses.
			const bool leve = t->telephone && w > 0.f;
			const NkVec3f coude = { 0.25f, 0.71f, 0.175f * w };
			const NkVec3f main = leve ? NkVec3f(0.43f, 0.87f, 0.07f) : NkVec3f(0.48f, 0.645f, 0.11f * w);
			membre({ 0.16f, 0.925f, 0.155f * w }, coude, 0.095f, t->haut); // la manche
			membre(coude, main, 0.07f, t->peau);
			partie(p.boule, main, { 0.11f, 0.07f, 0.08f }, t->peau);
			if (leve) partie(p.cube, main + NkVec3f(0.f, 0.075f, -0.01f), { 0.012f, 0.14f, 0.07f }, kNoir);
		}
	}

	// Les télés des cages, accrochées à plus de 2 m, penchent vers le joueur : 22 degrés, relevés sur photo pour
	// deux d'entre elles (entre 20 et 25). Leur écran regarde vers z minimal.
	NkMat4f PencheTele(const piece::Element &e) {
		return e.centre.y > 2.f ? NkMat4f::RotationX(NkAngle::FromDeg(-22.f)) : NkMat4f::Identity();
	}

	NkVec3f CouleurMur(const NkString &nom) {
		if (nom.StartsWith("mur_comptoir") || nom.StartsWith("mur_hall")) return kVert;
		if (nom.StartsWith("mur_petite") || nom.StartsWith("mur_fond")) return kMarbreBlanc;
		return kBeige;
	}

	void Dessiner(const Pinceau &p, const piece::Element &e) {
		if (e.type == "mur") Pave(p, e.centre, Epaissir(e, 0.01f).taille, CouleurMur(e.nom), 0.9f);
		else if (e.type == "montant") Montant(p, e);
		else if (e.type == "arche") Arche(p, e);
		else if (e.type == "muret") Muret(p, e);
		else if (e.type == "siege") Siege(p, e);
		else if (e.type == "volant") Volant(p, e);
		else if (e.type == "joueur") Joueur(p, e);
		else if (e.type == "tabouret") Tabouret(p, e);
		else if (e.type == "climatiseur" || e.type == "climatiseur_allume") Climatiseur(p, e);
		else if (e.type == "manege_avant") Manege(p, e, 24.f, 0.f);
		else if (e.type == "manege_arriere") Manege(p, e, -50.f, -35.f);
		else if (e.type == "casque") Casque(p, e);
		else if (e.type == "boite") Boite(p, e);
		else if (e.type == "tablette") Pave(p, e.centre, e.taille, kNoir, 0.6f);
		else if (e.type == "planche") PaveIncline(p, e.centre, e.taille, NkMat4f::RotationZ(NkAngle::FromDeg(-45.f)), kBlanc);
		else if (e.type == "porte") Pave(p, e.centre, Epaissir(e, 0.05f).taille, kBois, 0.4f);
		else if (e.type == "fenetre") {
			const piece::Element cadre = Epaissir(e, 0.04f), vitre = Epaissir(e, 0.05f);
			Pave(p, cadre.centre, cadre.taille, kBlanc);
			const bool lelongX = e.taille.x > e.taille.z;
			if (lelongX) Partie(p, vitre, { 0.05f, 0.05f, 0.f }, { 0.95f, 0.95f, 1.f }, kCiel, 0.2f);
			else Partie(p, vitre, { 0.f, 0.05f, 0.05f }, { 1.f, 0.95f, 0.95f }, kCiel, 0.2f);
		} else if (e.type == "tele" || e.type == "tele_allume" || e.type == "ecran") {
			const NkMat4f penche = PencheTele(e);
			PaveIncline(p, e.centre, e.taille, penche, kNoir);
			// L'écran, un peu plus petit que le cadre et 2 mm devant lui.
			const bool lelongX = e.taille.x > e.taille.z;
			// Visée par la télécommande : un cadre jaune qui dépasse de 5 cm, pour se voir de loin.
			if (e.vise)
				PaveIncline(p, e.centre, lelongX ? NkVec3f(e.taille.x + 0.1f, e.taille.y + 0.1f, e.taille.z - 0.01f)
												 : NkVec3f(e.taille.x - 0.01f, e.taille.y + 0.1f, e.taille.z + 0.1f), penche, kVise);
			PaveIncline(p, e.centre, lelongX ? NkVec3f(e.taille.x - 0.03f, e.taille.y - 0.03f, e.taille.z + 0.004f)
											 : NkVec3f(e.taille.x + 0.004f, e.taille.y - 0.03f, e.taille.z - 0.03f),
						penche, piece::EstAllume(e) ? kEcranAllume : kEcran);
		} else if (e.type == "etagere" || e.type == "tiroir" || e.nom == "comptoir") Creux(p, e);
		else if (e.type == "manette") Manette(p, e);
		else if (e.type == "telecommande") Telecommande(p, e);
		else if (e.type == "support" || e.type == "support_vide") Support(p, e);
		else if (e.type.StartsWith("affiche")) {
			// Visé par la main vide : le même cadre jaune qu'une télé.
			const bool lelongX = e.taille.x > e.taille.z;
			if (e.vise)
				Pave(p, e.centre, lelongX ? NkVec3f(e.taille.x + 0.1f, e.taille.y + 0.1f, e.taille.z - 0.01f)
										  : NkVec3f(e.taille.x - 0.01f, e.taille.y + 0.1f, e.taille.z + 0.1f), kVise);
			Pave(p, e.centre, e.taille, e.type == "affiche_finie" ? kRefuse : e.type == "affiche_allume" ? kTapis : kNoir);
		}
		else if (e.type == "place" || e.type == "pointeur") Pave(p, e.centre, e.taille, kRepere);
		else if (e.type == "place_remplie" || e.type == "pose_permise") Pave(p, e.centre, e.taille, kPermis);
		else if (e.type == "saut_permis" || e.type == "saut_refuse") { // un disque au sol, large comme le joueur
			Pinceau rond = p;
			rond.cube = p.galette;
			PaveIncline(rond, e.centre, e.taille, NkMat4f::Identity(), e.type == "saut_permis" ? kPermis : kRefuse);
		}
		else if (e.type == "pose_refusee") Pave(p, e.centre, e.taille, kRefuse);
		else if (e.type == "fauteuil") Fauteuils(p, e);
		else if (e.type == "cage" || e.type == "cage_cote") Cage(p, e);
		else if (e.nom == "comptoir_bout") Pave(p, e.centre, e.taille, kBlanc, 0.4f);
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
		od.colorFmt = NkGPUFormat::NK_BGRA8_UNORM; // le format de la fenêtre : le kit prépare ses dessins pour lui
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
		oeil.coque = CreerCoque(oeil.moteur->GetMeshSystem());
		oeil.pied = CreerPied(oeil.moteur->GetMeshSystem());
		oeil.galette = CreerGalette(oeil.moteur->GetMeshSystem());
		oeil.anneau = CreerAnneau(oeil.moteur->GetMeshSystem());
		oeil.membre = CreerArrondi(oeil.moteur->GetMeshSystem(), 0.2f, "membre");
		oeil.boule = CreerArrondi(oeil.moteur->GetMeshSystem(), 0.5f, "boule");
		if (!pbr) {
			NkMaterialSystem *materiaux = oeil.moteur->GetMaterials();
			oeil.materiau = materiaux->CreateInstance(materiaux->DefaultUnlit())->GetHandle();
		}
		return true;
	}

	void DessinerSalle(Oeil &oeil, NkICommandBuffer *cmd, const xr::NkXrView &vue, const NkVector<Element> &salle,
					  const NkVector<Element> &reperes) {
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
		const Pinceau p = { r3d, oeil.cube, oeil.materiau, oeil.coque, oeil.pied, oeil.galette, oeil.anneau, oeil.membre, oeil.boule };
		Pave(p, { -6.62f, -0.01f, 0.85f }, { 13.3f, 0.02f, 9.4f }, kSol, 0.25f);
		Pave(p, { -6.62f, 2.51f, 0.85f }, { 13.3f, 0.02f, 9.4f }, kBlanc, 0.9f);
		for (usize i = 0; i < salle.Size(); ++i) Dessiner(p, salle[i]);
		for (usize i = 0; i < reperes.Size(); ++i) Dessiner(p, reperes[i]);
		if (auto *graphe = oeil.moteur->GetRenderGraph()) graphe->Execute(cmd);
	}

} // namespace piece
