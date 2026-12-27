// L'arrangement de la salle, gardé dans un fichier JSON : la place des objets, et ce qui est allumé.
#pragma once

#include "piece.h"

namespace piece {

	// Un nombre calculé sur toute la salle : noms, places, tailles, appareils allumés. Il change si l'un d'eux change.
	nkentseu::uint32 Empreinte(const nkentseu::NkVector<Element> &salle);

	// Faux si le fichier ne peut pas être écrit. L'ancien n'est remplacé qu'une fois le nouveau écrit en entier.
	bool Enregistrer(const char *chemin, const nkentseu::NkVector<Element> &salle);

	// Remet les objets et les appareils comme dans le fichier. Si le fichier est absent, abîmé ou fait pour une autre
	// salle, rend faux et ne change rien.
	bool Recharger(const char *chemin, nkentseu::NkVector<Element> &salle);

} // namespace piece
