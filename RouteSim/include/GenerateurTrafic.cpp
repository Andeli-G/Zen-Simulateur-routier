#include "GenerateurTrafic.hpp"

#include <array>
#include <cstddef>
#include <stdexcept>

GenerateurTrafic::GenerateurTrafic(PlacementManuel &placement)
	: placement_(placement), moteurAleatoire_(std::random_device{}()) {}

void GenerateurTrafic::definirDebit(int vehiculesParMinute, Horloge::time_point maintenant) {
	if (vehiculesParMinute < 0 || vehiculesParMinute > kDebitMaximum)
		throw std::out_of_range("Le débit doit être compris entre 0 et 30 véhicules par minute.");

	debitVehiculesParMinute_ = vehiculesParMinute;
	if (vehiculesParMinute == 0) {
		prochaineArrivee_ = Horloge::time_point::max();
		return;
	}

	const auto intervalle = std::chrono::duration_cast<Horloge::duration>(
		std::chrono::duration<double>(60.0 / vehiculesParMinute));
	prochaineArrivee_ = maintenant + intervalle;
}

std::optional<ResultatPlacement> GenerateurTrafic::actualiser(Horloge::time_point maintenant) {
	if (debitVehiculesParMinute_ == 0 || maintenant < prochaineArrivee_)
		return std::nullopt;

	std::uniform_int_distribution<int> branche(0, Topologie::kNombreBranches - 1);
	std::uniform_int_distribution<int> voie(0, 1);
	std::uniform_int_distribution<int> type(0, 3);
	constexpr std::array<VehicleType, 4> types = {
		VehicleType::Car,
		VehicleType::Bus,
		VehicleType::Truck,
		VehicleType::Motorcycle
	};

	const int origine = branche(moteurAleatoire_);
	const int destination = branche(moteurAleatoire_);
	const VehicleType typeVehicule = types[static_cast<std::size_t>(type(moteurAleatoire_))];

	const auto intervalle = std::chrono::duration_cast<Horloge::duration>(
		std::chrono::duration<double>(60.0 / debitVehiculesParMinute_));
	prochaineArrivee_ = maintenant + intervalle;
	return placement_.placerVehicule(origine, voie(moteurAleatoire_), typeVehicule, destination);
}
