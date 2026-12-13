#pragma once

#include "Topologie.hpp"
#include "vehicle.hpp"
#include <memory>
#include <vector>

enum class ResultatPlacement {
	Reussi,
	CapaciteAtteinte,
	PermissionRefusee,
	VoieIncoherente
};

struct UsagerPlace {
	std::unique_ptr<RoadEntity> entite;
	int ressourceId = -1;
	int brancheSortie = -1;
	int voieSortie = 0;
	int destinationPieton = -1;
	int ressourcePrecedenteId = -1;
	float progression = 1.f;
	bool sortieEnCours = false;
};

// État minimal du placement manuel : possède les usagers et leurs ressources.
// Le dessin ne décide pas lui-même où ils sont placés.
class PlacementManuel {
private:
	const Topologie &topologie_;
	std::vector<UsagerPlace> usagers_;
	int prochaineDestinationPieton_ = 1;

	ResultatPlacement ajouter(std::unique_ptr<RoadEntity> entite, int ressourceId,
						 int brancheSortie = -1, int voieSortie = 0,
						 int destinationPieton = -1);

public:
	explicit PlacementManuel(const Topologie &topologie) : topologie_(topologie) {}

	ResultatPlacement placerVehicule(int branche, int voie);
	ResultatPlacement placerVehicule(int branche, int voie, VehicleType type, int brancheSortie);
	ResultatPlacement placerPieton(int branche, int coteTrottoir);
	ResultatPlacement placerPietonPassage(int branche);
	int avancer();
	void actualiserAnimation(float secondes);
	int nombreUsagersSur(int ressourceId) const;
	const std::vector<UsagerPlace> &usagers() const { return usagers_; }
	bool verifier() const;
};
