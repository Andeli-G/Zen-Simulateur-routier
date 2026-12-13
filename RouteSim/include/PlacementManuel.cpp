#include "PlacementManuel.hpp"

#include "PDestrian.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <unordered_map>
#include <utility>
#include <vector>

namespace {
constexpr float kDureeRessource = 1.2f;

float dureeDeplacement(const RoadEntity &entite) {
	const int vitesseMaximale = entite.getSpeedProperties().maxSpeed;
	return kDureeRessource / static_cast<float>(std::max(1, vitesseMaximale));
}

int prochainTrottoir(const Topologie &topologie, const UsagerPlace &usager) {
	const Ressource &courante = topologie.ressource(usager.ressourceId);
	if (courante.type() == TypeRessource::PassagePieton) {
		return topologie.entreeTrottoir(
			courante.position().branche, usager.destinationPieton);
	}

	if (courante.type() == TypeRessource::EntreeTrottoir)
		return courante.position().voie == usager.destinationPieton
			? topologie.blocTrottoir(
				courante.position().branche, courante.position().voie, 0)
			: topologie.passagePieton(courante.position().branche);

	if (courante.type() == TypeRessource::SortieTrottoir)
		return -1;

	if (courante.type() != TypeRessource::Trottoir)
		return -1;

	const PositionRessource &position = courante.position();
	if (position.voie == usager.destinationPieton) {
		if (position.segment + 1 < Topologie::kBlocsParCoteTrottoir)
			return topologie.blocTrottoir(
				position.branche, position.voie, position.segment + 1);
		return topologie.sortieTrottoir(position.branche, position.voie);
	}

	if (position.segment > 0)
		return topologie.blocTrottoir(
			position.branche, position.voie, position.segment - 1);
	return topologie.entreeTrottoir(position.branche, position.voie);
}
} // namespace

ResultatPlacement PlacementManuel::ajouter(std::unique_ptr<RoadEntity> entite,
									   int ressourceId, int brancheSortie,
									   int voieSortie, int destinationPieton) {
	const Ressource &ressource = topologie_.ressource(ressourceId);
	if (!ressource.autorise(entite->getKind()))
		return ResultatPlacement::PermissionRefusee;
	if (nombreUsagersSur(ressourceId) >= ressource.capacite())
		return ResultatPlacement::CapaciteAtteinte;

	entite->recordAcquire();
	usagers_.push_back({std::move(entite), ressourceId, brancheSortie,
						voieSortie, destinationPieton});
	return ResultatPlacement::Reussi;
}

ResultatPlacement PlacementManuel::placerVehicule(int branche, int voie) {
	return placerVehicule(branche, voie, VehicleType::Car, branche);
}

ResultatPlacement PlacementManuel::placerVehicule(int branche, int voie,
											  VehicleType type, int brancheSortie) {
	if (brancheSortie < 0 || brancheSortie >= Topologie::kNombreBranches)
		throw std::out_of_range("Branche de sortie invalide.");
	const int ressourceId = topologie_.entree(branche, voie);
	if (voie != Topologie::voieEntreeAutorisee(branche))
		return ResultatPlacement::VoieIncoherente;
	const int voieSortie = Topologie::voieSortieAutorisee(brancheSortie);
	return ajouter(std::make_unique<Vehicle>(type), ressourceId, brancheSortie,
				   voieSortie);
}

ResultatPlacement PlacementManuel::placerPietonPassage(int branche) {
	const int destination = prochaineDestinationPieton_;
	const int ressourceId = topologie_.passagePieton(branche);
	const ResultatPlacement resultat = ajouter(
		std::make_unique<PDestrian>("Adulte", HumanAges::Adult),
		ressourceId, -1, 0, destination);
	if (resultat == ResultatPlacement::Reussi)
		prochaineDestinationPieton_ = 1 - prochaineDestinationPieton_;
	return resultat;
}

ResultatPlacement PlacementManuel::placerPieton(int branche, int coteTrottoir) {
	if (coteTrottoir < 0 || coteTrottoir >= 2)
		throw std::out_of_range("Section de trottoir invalide.");
	const int ressourceId = topologie_.trottoir(branche, coteTrottoir);
	return ajouter(std::make_unique<PDestrian>("Adulte", HumanAges::Adult),
				   ressourceId, -1, 0, 1 - coteTrottoir);
}

int PlacementManuel::nombreUsagersSur(int ressourceId) const {
	int nombre = 0;
	for (const UsagerPlace &usager : usagers_)
		if (usager.ressourceId == ressourceId ||
			usager.ressourcePrecedenteId == ressourceId)
			++nombre;
	return nombre;
}

int PlacementManuel::avancer() {
	struct Intention {
		std::size_t index;
		int destination;
		bool sortie;
		bool vehiculeAnneau;
		int categoriePriorite;
		int priorite;
		int attente;
	};

	auto destinationDisponible = [&](int ressourceId, int ressourceSource) {
		const Ressource &destination = topologie_.ressource(ressourceId);
		if (nombreUsagersSur(ressourceId) >= destination.capacite())
			return false;
		for (int conflit : topologie_.enConflitAvec(ressourceId))
			if (conflit != ressourceSource && nombreUsagersSur(conflit) > 0)
				return false;
		return true;
	};
	auto attendre = [](UsagerPlace &usager) {
		usager.entite->setPhase(ProcessPhase::Attend);
		usager.entite->setSpeed(0);
		usager.entite->incrementWaitingTicks();
		if (usager.entite->getKind() == ProcessKind::Vehicle &&
			usager.entite->getWaitingTicks() % 30 == 0) {
			if (auto *vehicule = dynamic_cast<Vehicle *>(usager.entite.get()))
				vehicule->adjustNice(-1);
		}
	};

	std::vector<Intention> intentions;
	for (std::size_t index = 0; index < usagers_.size(); ++index) {
		UsagerPlace &usager = usagers_[index];
		if (!usager.entite || usager.ressourcePrecedenteId >= 0 ||
			usager.sortieEnCours)
			continue;

		const Ressource &courante = topologie_.ressource(usager.ressourceId);
		int destinationChoisie = -1;
		bool sortie = false;
		auto *vehicule = dynamic_cast<Vehicle *>(usager.entite.get());
		if (usager.entite->getKind() == ProcessKind::Vehicle) {
			if (!vehicule)
				throw std::logic_error("Une entité véhicule doit être une instance de Vehicle.");
			if (courante.type() == TypeRessource::VoieSortie) {
				sortie = true;
			} else if (courante.type() == TypeRessource::BlocAnneau) {
				const PositionRessource &position = courante.position();
				const int secteurSortie =
					(Topologie::kSecteursBranches[usager.brancheSortie] + 1) %
					Topologie::kBlocsParVoieAnneau;

				if (position.segment == secteurSortie && position.voie == 0) {
					const int zoneSortie = topologie_.sortiePassageVehicule(
						usager.brancheSortie, usager.voieSortie);
					const int voieSortie = topologie_.sortie(
						usager.brancheSortie, usager.voieSortie);
					if (destinationDisponible(zoneSortie, usager.ressourceId) &&
						destinationDisponible(voieSortie, zoneSortie))
						destinationChoisie = zoneSortie;
				}

				if (position.segment == secteurSortie && position.voie == 1) {
					const int voieExterieure =
						topologie_.blocAnneau(0, position.segment);
					if (destinationDisponible(voieExterieure, usager.ressourceId))
						destinationChoisie = voieExterieure;
				}

				if (destinationChoisie < 0) {
					for (int suivante : topologie_.suivantes(usager.ressourceId)) {
						if (topologie_.ressource(suivante).type() ==
								TypeRessource::BlocAnneau &&
							destinationDisponible(suivante, usager.ressourceId)) {
							destinationChoisie = suivante;
							break;
						}
					}
				}

				if (destinationChoisie < 0) {
					const int voieAdjacente = topologie_.blocAnneau(
						1 - position.voie, position.segment);
					if (destinationDisponible(voieAdjacente, usager.ressourceId))
						destinationChoisie = voieAdjacente;
				}
			} else {
				for (int suivante : topologie_.suivantes(usager.ressourceId)) {
					if (destinationDisponible(suivante, usager.ressourceId)) {
						destinationChoisie = suivante;
						break;
					}
				}
			}
		} else if (usager.entite->getKind() == ProcessKind::Pedestrian) {
			if (courante.type() == TypeRessource::Trottoir ||
				courante.type() == TypeRessource::PassagePieton ||
				courante.type() == TypeRessource::EntreeTrottoir ||
				courante.type() == TypeRessource::SortieTrottoir) {
				destinationChoisie = prochainTrottoir(topologie_, usager);
				sortie = destinationChoisie < 0;
			}
		}

		if (sortie || (destinationChoisie >= 0 &&
					   destinationDisponible(destinationChoisie, usager.ressourceId))) {
			int categoriePriorite = 1;
			if (vehicule) {
				categoriePriorite = vehicule->isEmergency() ? 0
					: vehicule->isInRing() ? 2 : 3;
			}
			intentions.push_back({
				index,
				destinationChoisie,
				sortie,
				vehicule && vehicule->isInRing(),
				categoriePriorite,
				usager.entite->effectivePriority(),
				usager.entite->getWaitingTicks()
			});
		} else {
			attendre(usager);
		}
	}

	std::stable_sort(intentions.begin(), intentions.end(),
		[&](const Intention &a, const Intention &b) {
			if (a.categoriePriorite != b.categoriePriorite)
				return a.categoriePriorite < b.categoriePriorite;
			if (a.priorite != b.priorite)
				return a.priorite < b.priorite;
			if (a.attente != b.attente)
				return a.attente > b.attente;
			return a.index < b.index;
		});

	// Réservation exclusive des ressources conflictuelles pour ce pas; la
	// ressource choisie reste détenue pendant toute l'animation.
	std::vector<int> verrousConflit;
	std::unordered_map<int, int> demandesRessource;
	std::vector<Intention> acceptees;
	for (const Intention &intention : intentions) {
		if (!intention.sortie) {
			const int destination = intention.destination;
			const Ressource &ressource = topologie_.ressource(destination);
			bool conflitVerrou = false;
			for (int verrou : verrousConflit) {
				if (verrou == destination) {
					conflitVerrou = true;
					break;
				}
				const auto &conflits = topologie_.enConflitAvec(destination);
				if (std::find(conflits.begin(), conflits.end(), verrou) !=
					conflits.end()) {
					conflitVerrou = true;
					break;
				}
			}
			if (conflitVerrou ||
				nombreUsagersSur(destination) + demandesRessource[destination] >=
					ressource.capacite()) {
				UsagerPlace &bloque = usagers_[intention.index];
				attendre(bloque);
				continue;
			}
			++demandesRessource[destination];
			if (!topologie_.enConflitAvec(destination).empty())
				verrousConflit.push_back(destination);
		}
		acceptees.push_back(intention);
	}

	for (const Intention &intention : acceptees) {
		UsagerPlace &usager = usagers_[intention.index];
		if (intention.sortie) {
			usager.ressourcePrecedenteId = usager.ressourceId;
			usager.ressourceId = -1;
			usager.sortieEnCours = true;
			usager.progression = 0.f;
		} else {
			usager.entite->recordAcquire();
			usager.ressourcePrecedenteId = usager.ressourceId;
			usager.ressourceId = intention.destination;
			usager.sortieEnCours = false;
			usager.progression = 0.f;
			usager.entite->setSpeed(
				usager.entite->getSpeedProperties().maxSpeed);
			if (intention.vehiculeAnneau ||
				topologie_.ressource(intention.destination).type() ==
					TypeRessource::BlocAnneau) {
				if (auto *vehicule =
						dynamic_cast<Vehicle *>(usager.entite.get()))
					vehicule->setInRing(true);
			}
		}
		usager.entite->setPhase(ProcessPhase::Roule);
		usager.entite->resetWaitingTicks();
	}

	return static_cast<int>(acceptees.size());
}

void PlacementManuel::actualiserAnimation(float secondes) {
	if (!std::isfinite(secondes) || secondes < 0.f)
		throw std::invalid_argument("Le temps d'animation doit être positif et fini.");

	for (UsagerPlace &usager : usagers_) {
		if (usager.ressourcePrecedenteId < 0)
			continue;
		const float duree = dureeDeplacement(*usager.entite);
		usager.progression = std::min(1.f, usager.progression + secondes / duree);
		if (usager.progression < 1.f)
			continue;
		if (!usager.entite->recordRelease())
			throw std::logic_error("Impossible de libérer la ressource précédente.");
		usager.ressourcePrecedenteId = -1;
		if (usager.sortieEnCours) {
			usager.entite->markExited();
			if (auto *vehicule = dynamic_cast<Vehicle *>(usager.entite.get()))
				vehicule->setInRing(false);
		}
	}
	usagers_.erase(std::remove_if(usagers_.begin(), usagers_.end(),
		[](const UsagerPlace &usager) {
			return usager.entite && usager.entite->hasExited();
		}), usagers_.end());
}

bool PlacementManuel::verifier() const {
	for (const UsagerPlace &usager : usagers_) {
		if (!usager.entite)
			return false;
		const bool enMouvement = usager.ressourcePrecedenteId >= 0;
		const int ressourcesDetenues =
			enMouvement && !usager.sortieEnCours ? 2 : 1;
		if (usager.entite->heldCount() != ressourcesDetenues)
			return false;
		if (usager.ressourcePrecedenteId >= 0 &&
			(usager.ressourcePrecedenteId >= topologie_.nombreRessources() ||
			 !topologie_.ressource(usager.ressourcePrecedenteId)
				  .autorise(usager.entite->getKind())))
			return false;
		if (usager.sortieEnCours != (usager.ressourceId < 0))
			return false;
		if (usager.ressourceId >= 0) {
			if (usager.ressourceId >= topologie_.nombreRessources())
				return false;
			const Ressource &ressource = topologie_.ressource(usager.ressourceId);
			if (!ressource.autorise(usager.entite->getKind()))
				return false;
		}
		if (usager.entite->getKind() == ProcessKind::Vehicle &&
			(usager.brancheSortie < 0 ||
			 usager.brancheSortie >= Topologie::kNombreBranches ||
			 usager.voieSortie < 0 || usager.voieSortie >= 2))
			return false;
		if (usager.entite->getKind() == ProcessKind::Pedestrian &&
			(usager.destinationPieton < 0 || usager.destinationPieton >= 2))
			return false;
	}
	for (const Ressource &ressource : topologie_.ressources())
		if (nombreUsagersSur(ressource.id()) > ressource.capacite())
			return false;
	return true;
}
