#pragma once

#include "PlacementManuel.hpp"

#include <chrono>
#include <optional>
#include <random>

class GenerateurTrafic {
public:
	using Horloge = std::chrono::steady_clock;
	static constexpr int kDebitMaximum = 30;

private:
	PlacementManuel &placement_;
	std::mt19937 moteurAleatoire_;
	int debitVehiculesParMinute_ = 0;
	Horloge::time_point prochaineArrivee_ = Horloge::time_point::max();

public:
	explicit GenerateurTrafic(PlacementManuel &placement);

	void definirDebit(int vehiculesParMinute,
					  Horloge::time_point maintenant = Horloge::now());
	int debit() const { return debitVehiculesParMinute_; }

	std::optional<ResultatPlacement> actualiser(
		Horloge::time_point maintenant = Horloge::now());
};
