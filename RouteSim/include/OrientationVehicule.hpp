#pragma once

#include "Topologie.hpp"

#include <cmath>
#include <stdexcept>

namespace OrientationVehicule {
inline float normaliserDegres(float degres) {
	const float normalise = std::fmod(degres, 360.f);
	return normalise < 0.f ? normalise + 360.f : normalise;
}

inline float voieDroiteDegres(int branche, bool versSortie) {
	if (branche < 0 || branche >= Topologie::kNombreBranches)
		throw std::out_of_range("Branche invalide pour orienter le véhicule.");
	return normaliserDegres(90.f + 90.f * static_cast<float>(branche) +
		(versSortie ? 180.f : 0.f));
}

inline float anneauDegres(float indiceBloc) {
	// Le sprite pointe vers l'est; l'indice décroissant impose une tangente.
	const float angleTangent = 180.f + indiceBloc * 360.f /
		static_cast<float>(Topologie::kBlocsParVoieAnneau);
	return normaliserDegres(angleTangent);
}

inline float ressourceDegres(const Ressource &ressource) {
	const PositionRessource &position = ressource.position();
	if (ressource.type() == TypeRessource::BlocAnneau)
		return anneauDegres(static_cast<float>(position.segment));

	const bool versSortie =
		ressource.type() == TypeRessource::SortiePassagePieton ||
		ressource.type() == TypeRessource::VoieSortie;
	return voieDroiteDegres(position.branche, versSortie);
}

inline float interpolerDegres(float depart, float arrivee, float progression) {
	const float difference = std::fmod(arrivee - depart + 540.f, 360.f) - 180.f;
	return normaliserDegres(depart + difference * progression);
}
} // namespace OrientationVehicule																																																																
