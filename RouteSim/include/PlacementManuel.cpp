#include "PlacementManuel.hpp"

#include "PDestrian.hpp"

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <unordered_map>
#include <utility>
#include <vector>

ResultatPlacement PlacementManuel::ajouter(std::unique_ptr<RoadEntity> entite, int ressourceId,
									   int brancheSortie) {
	const Ressource &ressource = topologie_.ressource(ressourceId);
	if (!ressource.autorise(entite->getKind()))
		return ResultatPlacement::PermissionRefusee;
	if (nombreUsagersSur(ressourceId) >= ressource.capacite())
		return ResultatPlacement::CapaciteAtteinte;

	entite->recordAcquire();
	usagers_.push_back({std::move(entite), ressourceId, brancheSortie});
	return ResultatPlacement::Reussi;
}

ResultatPlacement PlacementManuel::placerVehicule(int branche, int voie) {
	return placerVehicule(branche, voie, VehicleType::Car, branche);
}

ResultatPlacement PlacementManuel::placerVehicule(int branche, int voie, VehicleType type,
											  int brancheSortie) {
	if (brancheSortie < 0 || brancheSortie >= Topologie::kNombreBranches)
		throw std::out_of_range("Branche de sortie invalide.");
	const int ressourceId = topologie_.entree(branche, voie);
	return ajouter(std::make_unique<Vehicle>(type), ressourceId, brancheSortie);
}

ResultatPlacement PlacementManuel::placerPietonPassage(int branche) {
	const int ressourceId = topologie_.passagePieton(branche);
	return ajouter(std::make_unique<PDestrian>("Adulte", HumanAges::Adult), ressourceId);
}

ResultatPlacement PlacementManuel::placerPieton(int branche, int coteTrottoir) {
	const int ressourceId = topologie_.trottoir(branche, coteTrottoir);
	return ajouter(std::make_unique<PDestrian>("Adulte", HumanAges::Adult), ressourceId);
}

int PlacementManuel::nombreUsagersSur(int ressourceId) const {
	int nombre = 0;
	for (const UsagerPlace &usager : usagers_)
		if (usager.ressourceId == ressourceId)
			++nombre;
	return nombre;
}

int PlacementManuel::avancer() {
	struct Intention {
		std::size_t index;
		int destination;
		bool sortie;
		Vehicle *vehicule;
	};

	auto destinationDisponible = [&](int ressourceId) {
		const Ressource &destination = topologie_.ressource(ressourceId);
		if (nombreUsagersSur(ressourceId) >= destination.capacite())
			return false;
		for (int conflit : topologie_.enConflitAvec(ressourceId))
			if (nombreUsagersSur(conflit) > 0)
				return false;
		return true;
	};

	std::vector<Intention> intentions;
	for (std::size_t index = 0; index < usagers_.size(); ++index) {
		UsagerPlace &usager = usagers_[index];
		if (!usager.entite || usager.entite->getKind() != ProcessKind::Vehicle)
			continue;
		if (usager.entite->heldCount() != 1)
			throw std::logic_error("Un véhicule doit occuper exactement une ressource.");
		auto *vehicule = dynamic_cast<Vehicle *>(usager.entite.get());
		if (!vehicule)
			throw std::logic_error("Une entité véhicule doit être une instance de Vehicle.");

		const Ressource &courante = topologie_.ressource(usager.ressourceId);
		if (courante.type() == TypeRessource::VoieSortie) {
			intentions.push_back({index, -1, true, vehicule});
			continue;
		}

		int destinationChoisie = -1;
		if (courante.type() == TypeRessource::BlocAnneau) {
			const PositionRessource &position = courante.position();
			const int secteurSortie =
				(Topologie::kSecteursBranches[usager.brancheSortie] + 1) %
				Topologie::kBlocsParVoieAnneau;

			if (position.segment == secteurSortie) {
				if (position.voie == 0) {
					const int sortie = topologie_.sortiePassageVehicule(
						usager.brancheSortie, 0);
					const int voieSortie = topologie_.sortie(
						usager.brancheSortie, 0);
					if (destinationDisponible(sortie) &&
						destinationDisponible(voieSortie))
						destinationChoisie = sortie;
				} else {
					const int voieExterieure =
						topologie_.blocAnneau(0, position.segment);
					if (destinationDisponible(voieExterieure))
						destinationChoisie = voieExterieure;
				}
			}

			if (destinationChoisie < 0) {
				for (int suivante : topologie_.suivantes(usager.ressourceId)) {
					if (topologie_.ressource(suivante).type() ==
							TypeRessource::BlocAnneau &&
						destinationDisponible(suivante)) {
						destinationChoisie = suivante;
						break;
					}
				}
			}

			if (destinationChoisie < 0) {
				const int voieAdjacente = topologie_.blocAnneau(
					1 - position.voie, position.segment);
				if (destinationDisponible(voieAdjacente))
					destinationChoisie = voieAdjacente;
			}
		} else {
			for (int suivante : topologie_.suivantes(usager.ressourceId)) {
				if (destinationDisponible(suivante)) {
					destinationChoisie = suivante;
					break;
				}
			}
		}

		if (destinationChoisie >= 0)
			intentions.push_back({index, destinationChoisie, false, vehicule});
	}

	std::vector<bool> bloquees(intentions.size(), false);
	std::unordered_map<int, int> demandes;
	for (const Intention &intention : intentions)
		if (!intention.sortie)
			++demandes[intention.destination];

	for (std::size_t i = 0; i < intentions.size(); ++i) {
		const Intention &intention = intentions[i];
		if (intention.sortie)
			continue;
		const Ressource &destination = topologie_.ressource(intention.destination);
		if (nombreUsagersSur(intention.destination) +
				demandes[intention.destination] > destination.capacite())
			bloquees[i] = true;

		for (std::size_t j = i + 1; j < intentions.size(); ++j) {
			if (intentions[j].sortie)
				continue;
			const auto &conflits = topologie_.enConflitAvec(intention.destination);
			const int autreDestination = intentions[j].destination;
			if (std::find(conflits.begin(), conflits.end(), autreDestination) !=
				conflits.end()) {
				bloquees[i] = true;
				bloquees[j] = true;
			}
		}
	}

	std::vector<bool> avancees(usagers_.size(), false);
	int nombreAvancees = 0;
	for (std::size_t i = 0; i < intentions.size(); ++i) {
		if (bloquees[i])
			continue;
		const Intention &intention = intentions[i];
		UsagerPlace &usager = usagers_[intention.index];
		if (intention.sortie) {
			if (!usager.entite->recordRelease())
				throw std::logic_error("Impossible de libérer la dernière ressource du véhicule.");
			usager.entite->markExited();
			intention.vehicule->setInRing(false);
		} else {
			usager.entite->recordAcquire();
			if (!usager.entite->recordRelease())
				throw std::logic_error("Impossible de libérer la ressource précédente du véhicule.");
			usager.ressourceId = intention.destination;
			if (topologie_.ressource(intention.destination).type() ==
				TypeRessource::BlocAnneau)
				intention.vehicule->setInRing(true);
		}
		usager.entite->setPhase(ProcessPhase::Roule);
		usager.entite->resetWaitingTicks();
		avancees[intention.index] = true;
		++nombreAvancees;
	}

	for (std::size_t index = 0; index < usagers_.size(); ++index) {
		UsagerPlace &usager = usagers_[index];
		if (usager.entite && usager.entite->getKind() == ProcessKind::Vehicle &&
			!avancees[index]) {
			usager.entite->setPhase(ProcessPhase::Attend);
			usager.entite->incrementWaitingTicks();
		}
	}
	usagers_.erase(std::remove_if(usagers_.begin(), usagers_.end(),
		[](const UsagerPlace &usager) {
			return usager.entite && usager.entite->hasExited();
		}), usagers_.end());

	return nombreAvancees;
}

bool PlacementManuel::verifier() const {
	for (const UsagerPlace &usager : usagers_) {
		if (!usager.entite || usager.ressourceId < 0 || usager.ressourceId >= topologie_.nombreRessources())
			return false;
		const Ressource &ressource = topologie_.ressource(usager.ressourceId);
		if (!ressource.autorise(usager.entite->getKind()) || usager.entite->heldCount() != 1)
			return false;
		if (usager.entite->getKind() == ProcessKind::Vehicle &&
			(usager.brancheSortie < 0 || usager.brancheSortie >= Topologie::kNombreBranches))
			return false;
	}
	for (const Ressource &ressource : topologie_.ressources())
		if (nombreUsagersSur(ressource.id()) > ressource.capacite())
			return false;
	return true;
}
