#include "PlacementManuel.hpp"

#include <cstdlib>

namespace {
void verifier(bool condition) {
	if (!condition)
		std::abort();
}

void lesVehiculesProgressentJusquaLaSortie() {
	Topologie topologie;
	PlacementManuel placement(topologie);
	verifier(placement.placerVehicule(0, 0, VehicleType::Car, 1) ==
			 ResultatPlacement::Reussi);

	for (int pas = 0; pas < 30 && !placement.usagers().empty(); ++pas)
		placement.avancer();

	verifier(placement.usagers().empty());
	verifier(placement.verifier());
}

void uneSortieEnConflitEstReportee() {
	Topologie topologie;
	PlacementManuel placement(topologie);
	verifier(placement.placerVehicule(0, 0, VehicleType::Car, 1) ==
			 ResultatPlacement::Reussi);
	verifier(placement.placerPietonPassage(1) == ResultatPlacement::Reussi);

	for (int pas = 0; pas < 30; ++pas)
		placement.avancer();

	verifier(placement.usagers().size() == 2);
	verifier(topologie.ressource(placement.usagers().front().ressourceId).type() ==
			 TypeRessource::BlocAnneau);
	verifier(placement.verifier());
}

void uneVoieDeSortieOccupeeReporteLeVehiculeAuTourSuivant() {
	Topologie topologie;
	PlacementManuel placement(topologie);
	verifier(placement.placerVehicule(0, 0, VehicleType::Car, 1) ==
			 ResultatPlacement::Reussi);

	for (int pas = 0; pas < 5; ++pas)
		placement.avancer();
	verifier(placement.placerVehicule(2, 0, VehicleType::Car, 1) ==
			 ResultatPlacement::Reussi);
	for (int pas = 0; pas < 9; ++pas)
		placement.avancer();

	verifier(placement.usagers().size() == 1);
	verifier(topologie.ressource(placement.usagers().front().ressourceId).type() ==
			 TypeRessource::BlocAnneau);
	for (int pas = 0; pas < 30 && !placement.usagers().empty(); ++pas)
		placement.avancer();
	verifier(placement.usagers().empty());
	verifier(placement.verifier());
}

void deuxInsertionsSansConflitAvancentEnsemble() {
	Topologie topologie;
	PlacementManuel placement(topologie);
	verifier(placement.placerVehicule(0, 0, VehicleType::Car, 1) ==
			 ResultatPlacement::Reussi);
	verifier(placement.placerVehicule(2, 0, VehicleType::Car, 3) ==
			 ResultatPlacement::Reussi);

	for (int pas = 0; pas < 3; ++pas)
		placement.avancer();

	for (const UsagerPlace &usager : placement.usagers())
		verifier(topologie.ressource(usager.ressourceId).type() ==
				 TypeRessource::BlocAnneau);
	verifier(placement.verifier());
}
} // namespace

int main() {
	lesVehiculesProgressentJusquaLaSortie();
	uneSortieEnConflitEstReportee();
	uneVoieDeSortieOccupeeReporteLeVehiculeAuTourSuivant();
	deuxInsertionsSansConflitAvancentEnsemble();
}
