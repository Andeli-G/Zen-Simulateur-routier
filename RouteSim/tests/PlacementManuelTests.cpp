#include "PlacementManuel.hpp"
#include "OrientationVehicule.hpp"

#include <cstdlib>

namespace {
void verifier(bool condition) {
	if (!condition)
		std::abort();
}

void pas(PlacementManuel &placement) {
	placement.avancer();
	placement.actualiserAnimation(1.f);
}

void lesVehiculesParcourentLaTopologieEtSortent() {
	Topologie topologie;
	verifier(topologie.nombreRessources() == 114);
	verifier(topologie.verifier());
	for (int origine = 0; origine < Topologie::kNombreBranches; ++origine) {
		for (int destination = 0;
			 destination < Topologie::kNombreBranches; ++destination) {
			PlacementManuel placement(topologie);
			verifier(placement.placerVehicule(
				origine, 1 - Topologie::voieEntreeAutorisee(origine),
				VehicleType::Car, destination) ==
				ResultatPlacement::VoieIncoherente);
			verifier(placement.usagers().empty());
			verifier(placement.placerVehicule(
				origine, Topologie::voieEntreeAutorisee(origine),
				VehicleType::Car, destination) == ResultatPlacement::Reussi);

			for (int tick = 0;
				 tick < 40 && !placement.usagers().empty(); ++tick)
				pas(placement);

			verifier(placement.usagers().empty());
			verifier(placement.verifier());
		}
	}
}

void lesVehiculesSortentParLaVoieImposeeParLaBrancheDestination() {
	for (int brancheEntree = 0;
		 brancheEntree < Topologie::kNombreBranches; ++brancheEntree) {
		for (int brancheSortie = 0;
			 brancheSortie < Topologie::kNombreBranches; ++brancheSortie) {
			Topologie topologie;
			PlacementManuel placement(topologie);
			verifier(placement.placerVehicule(
				brancheEntree,
				Topologie::voieEntreeAutorisee(brancheEntree),
				VehicleType::Car, brancheSortie) ==
				ResultatPlacement::Reussi);

			bool voieSortieVerifiee = false;
			for (int tick = 0;
				 tick < 40 && !placement.usagers().empty(); ++tick) {
				placement.avancer();
				for (const UsagerPlace &usager : placement.usagers()) {
					if (usager.ressourceId < 0 ||
						topologie.ressource(usager.ressourceId).type() !=
							TypeRessource::VoieSortie)
						continue;
					const PositionRessource &position =
						topologie.ressource(usager.ressourceId).position();
					verifier(position.branche == brancheSortie);
					verifier(position.voie ==
						Topologie::voieSortieAutorisee(brancheSortie));
					voieSortieVerifiee = true;
				}
				placement.actualiserAnimation(1.f);
			}
			verifier(voieSortieVerifiee);
			verifier(placement.usagers().empty());
		}
	}
}

void lesVoiesCoherentesCorrespondentAuxQuatreBranches() {
	verifier(Topologie::voieEntreeAutorisee(0) == 0);
	verifier(Topologie::voieEntreeAutorisee(1) == 0);
	verifier(Topologie::voieEntreeAutorisee(2) == 1);
	verifier(Topologie::voieEntreeAutorisee(3) == 1);
	verifier(Topologie::voieSortieAutorisee(0) == 1);
	verifier(Topologie::voieSortieAutorisee(1) == 1);
	verifier(Topologie::voieSortieAutorisee(2) == 0);
	verifier(Topologie::voieSortieAutorisee(3) == 0);
}

void lesDeuxCotesDesPassagesOntDesRessourcesPietonnes() {
	Topologie topologie;
	verifier(topologie.verifier());
	for (int branche = 0; branche < Topologie::kNombreBranches; ++branche) {
		for (int cote = 0; cote < 2; ++cote) {
			verifier(topologie.ressource(
				topologie.entreeTrottoir(branche, cote))
				.permissions().pietons);
			verifier(topologie.ressource(
				topologie.sortieTrottoir(branche, cote))
				.permissions().pietons);
			for (int bloc = 0;
				 bloc < Topologie::kBlocsParCoteTrottoir; ++bloc)
				verifier(topologie.ressource(
					topologie.blocTrottoir(branche, cote, bloc))
					.permissions().pietons);
		}
	}
}

void lesPietonsTraversentLesBlocsDuTrottoirEtLePassage() {
	Topologie topologie;
	PlacementManuel placement(topologie);
	verifier(placement.placerPieton(0, 0) == ResultatPlacement::Reussi);

	for (int tick = 0; tick < 12 && !placement.usagers().empty(); ++tick)
		pas(placement);

	verifier(placement.usagers().empty());
	verifier(placement.verifier());
}

void lesPietonsUtilisentLesAccesDesDeuxTrottoirs() {
	for (int coteDepart = 0; coteDepart < 2; ++coteDepart) {
		Topologie topologie;
		PlacementManuel placement(topologie);
		const int coteDestination = 1 - coteDepart;
		verifier(placement.placerPieton(0, coteDepart) ==
				 ResultatPlacement::Reussi);

		bool entreeOrigineUtilisee = false;
		bool entreeDestinationUtilisee = false;
		bool sortieDestinationUtilisee = false;
		for (int tick = 0; tick < 16 && !placement.usagers().empty(); ++tick) {
			pas(placement);
			if (placement.usagers().empty())
				continue;
			const int ressource = placement.usagers()[0].ressourceId;
			entreeOrigineUtilisee = entreeOrigineUtilisee ||
				ressource == topologie.entreeTrottoir(0, coteDepart);
			entreeDestinationUtilisee = entreeDestinationUtilisee ||
				ressource == topologie.entreeTrottoir(0, coteDestination);
			sortieDestinationUtilisee = sortieDestinationUtilisee ||
				ressource == topologie.sortieTrottoir(0, coteDestination);
		}

		verifier(entreeOrigineUtilisee);
		verifier(entreeDestinationUtilisee);
		verifier(sortieDestinationUtilisee);
		verifier(placement.usagers().empty());
		verifier(placement.verifier());
	}
}

void lesPietonsPlacesSurLePassageAlternentLeurDestination() {
	Topologie topologie;
	PlacementManuel placement(topologie);
	verifier(placement.placerPietonPassage(0) == ResultatPlacement::Reussi);
	verifier(placement.placerPietonPassage(1) == ResultatPlacement::Reussi);
	verifier(placement.usagers()[0].destinationPieton == 1);
	verifier(placement.usagers()[1].destinationPieton == 0);
}

void uneTransitionAnimeEtReserveSesDeuxRessources() {
	Topologie topologie;
	PlacementManuel placement(topologie);
	verifier(placement.placerVehicule(0, 0, VehicleType::Car, 1) ==
			 ResultatPlacement::Reussi);
	const int entree = placement.usagers()[0].ressourceId;

	placement.avancer();
	const UsagerPlace &enMouvement = placement.usagers()[0];
	const int arrivee = enMouvement.ressourceId;
	verifier(enMouvement.ressourcePrecedenteId == entree);
	verifier(enMouvement.entite->heldCount() == 2);
	verifier(placement.nombreUsagersSur(entree) == 1);
	verifier(placement.nombreUsagersSur(arrivee) == 1);

	placement.actualiserAnimation(0.2f);
	verifier(placement.usagers()[0].progression > 0.f &&
			 placement.usagers()[0].progression < 1.f);
	verifier(placement.verifier());
	placement.actualiserAnimation(0.2f);
	verifier(placement.usagers()[0].ressourcePrecedenteId == -1);
	verifier(placement.usagers()[0].entite->heldCount() == 1);
	verifier(placement.nombreUsagersSur(entree) == 0);
	verifier(placement.verifier());
}

void lesVehiculesDansLanneauOntUnePrioriteRenforcee() {
	Topologie topologie;
	PlacementManuel placement(topologie);
	verifier(placement.placerVehicule(0, 0, VehicleType::Car, 2) ==
			 ResultatPlacement::Reussi);

	for (int tick = 0; tick < 3; ++tick)
		pas(placement);

	const auto *vehicule =
		dynamic_cast<const Vehicle *>(placement.usagers()[0].entite.get());
	verifier(vehicule && vehicule->isInRing());
	verifier(vehicule->getNice() == -1);
	verifier(vehicule->effectivePriority() <
			 vehicule->getBasePriority());
}

void lesVehiculesEntrantsLaissentPasserUnVehiculeDejaDansLanneau() {
	Topologie topologie;
	PlacementManuel placement(topologie);
	verifier(placement.placerVehicule(0, 0, VehicleType::Car, 2) ==
			 ResultatPlacement::Reussi);
	for (int tick = 0; tick < 3; ++tick)
		pas(placement);

	verifier(placement.placerVehicule(0, 0, VehicleType::Car, 1) ==
			 ResultatPlacement::Reussi);
	pas(placement);
	verifier(topologie.ressource(placement.usagers()[1].ressourceId).type() ==
			 TypeRessource::EntreePassagePieton);
	verifier(placement.verifier());
}

void leNiceDesVehiculesEnAttenteEvolue() {
	Topologie topologie;
	PlacementManuel placement(topologie);
	verifier(placement.placerVehicule(0, 0, VehicleType::Car, 2) ==
			 ResultatPlacement::Reussi);
	pas(placement);
	verifier(placement.placerVehicule(0, 0, VehicleType::Car, 1) ==
			 ResultatPlacement::Reussi);

	for (int tick = 0; tick < 30; ++tick)
		placement.avancer();

	const auto *vehicule =
		dynamic_cast<const Vehicle *>(placement.usagers()[1].entite.get());
	verifier(vehicule && vehicule->getNice() == -1);
}

void leSemaphoreNeLaisseQuUnVehiculeEntrerDansUneZoneEnConflit() {
	Topologie topologie;
	PlacementManuel placement(topologie);
	verifier(placement.placerVehicule(0, 0, VehicleType::Car, 2) ==
			 ResultatPlacement::Reussi);
	verifier(placement.placerVehicule(1, 0, VehicleType::Car, 3) ==
			 ResultatPlacement::Reussi);
	pas(placement);

	verifier(placement.avancer() == 1);
	placement.actualiserAnimation(1.f);
	int vehiculesDansZone = 0;
	for (const UsagerPlace &usager : placement.usagers())
		if (topologie.ressource(usager.ressourceId).type() ==
			TypeRessource::ZoneConflit)
			++vehiculesDansZone;
	verifier(vehiculesDansZone == 1);
	verifier(placement.verifier());
}

void lesOrientationsDesVoiesDroitesSuiventLeSensDeCirculation() {
	verifier(OrientationVehicule::voieDroiteDegres(0, false) == 90.f);
	verifier(OrientationVehicule::voieDroiteDegres(1, false) == 180.f);
	verifier(OrientationVehicule::voieDroiteDegres(2, false) == 270.f);
	verifier(OrientationVehicule::voieDroiteDegres(3, false) == 0.f);
	verifier(OrientationVehicule::voieDroiteDegres(0, true) == 270.f);
	verifier(OrientationVehicule::voieDroiteDegres(1, true) == 0.f);
	verifier(OrientationVehicule::voieDroiteDegres(2, true) == 90.f);
	verifier(OrientationVehicule::voieDroiteDegres(3, true) == 180.f);
}

void lesOrientationsDeLanneauDependentDeLIndiceDuBloc() {
	verifier(OrientationVehicule::anneauDegres(0.f) == 180.f);
	verifier(OrientationVehicule::anneauDegres(4.f) == 276.f);
	verifier(OrientationVehicule::anneauDegres(8.f) == 12.f);
	verifier(OrientationVehicule::anneauDegres(11.f) == 84.f);
	verifier(OrientationVehicule::anneauDegres(14.f) == 156.f);
	verifier(OrientationVehicule::interpolerDegres(350.f, 10.f, 0.5f) ==
			 0.f);
}
} // namespace

int main() {
	lesVehiculesParcourentLaTopologieEtSortent();
	lesVehiculesSortentParLaVoieImposeeParLaBrancheDestination();
	lesVoiesCoherentesCorrespondentAuxQuatreBranches();
	lesDeuxCotesDesPassagesOntDesRessourcesPietonnes();
	lesPietonsTraversentLesBlocsDuTrottoirEtLePassage();
	lesPietonsUtilisentLesAccesDesDeuxTrottoirs();
	lesPietonsPlacesSurLePassageAlternentLeurDestination();
	uneTransitionAnimeEtReserveSesDeuxRessources();
	lesVehiculesDansLanneauOntUnePrioriteRenforcee();
	lesVehiculesEntrantsLaissentPasserUnVehiculeDejaDansLanneau();
	leNiceDesVehiculesEnAttenteEvolue();
	leSemaphoreNeLaisseQuUnVehiculeEntrerDansUneZoneEnConflit();
	lesOrientationsDesVoiesDroitesSuiventLeSensDeCirculation();
	lesOrientationsDeLanneauDependentDeLIndiceDuBloc();
}
