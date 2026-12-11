#include "Ressource.hpp"

#include <stdexcept>
#include <utility>

Ressource::Ressource(int id,
					 TypeRessource type,
					 int capacite,
					 std::string nom,
					 PermissionsRessource permissions,
					 PositionRessource position)
	: id_(id),
	  type_(type),
	  capacite_(capacite),
	  nom_(std::move(nom)),
	  permissions_(permissions),
	  position_(position) {
	if (id_ < 0) {
		throw std::invalid_argument("L'identifiant d'une ressource doit être positif ou nul.");
	}
	if (capacite_ <= 0) {
		throw std::invalid_argument("La capacité d'une ressource doit être supérieure à zéro.");
	}
	if (!permissions_.vehicules && !permissions_.pietons) {
		throw std::invalid_argument("Une ressource doit autoriser au moins une catégorie d'usager.");
	}
	if (permissions_.vehicules && capacite_ != 1) {
		throw std::invalid_argument("Une ressource accessible aux véhicules est exclusive (capacité 1).");
	}
}

bool Ressource::autorise(ProcessKind usager) const {
	switch (usager) {
	case ProcessKind::Vehicle:
		return permissions_.vehicules;
	case ProcessKind::Pedestrian:
		return permissions_.pietons;
	}
	return false;
}
