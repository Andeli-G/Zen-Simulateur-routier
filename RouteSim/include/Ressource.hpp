#pragma once

#include "RoadEntity.hpp"
#include <string>

// Nature des zones discrètes qui composent la route et ses espaces piétons.
enum class TypeRessource {
	VoieAcces,
	VoieSortie,
	BlocAnneau,
	ZoneConflit,
	EntreePassagePieton,
	SortiePassagePieton,
	EntreeTrottoir,
	SortieTrottoir,
	Trottoir,
	PassagePieton
};

// Permissions d'usage. Elles indiquent qui peut demander cette ressource;
// elles ne décident pas à elles seules si l'accès est sûr à un instant donné.
struct PermissionsRessource {
	bool vehicules = false;
	bool pietons = false;
};

// Coordonnées logiques utiles pour construire la topologie du giratoire.
struct PositionRessource {
	int branche = -1;
	int voie = -1;
	int segment = -1;
	int passagePieton = -1;
	bool pointArret = false;
	bool pointInsertion = false;
};

class Ressource {
private:
	int id_;
	TypeRessource type_;
	int capacite_;
	std::string nom_;
	PermissionsRessource permissions_;
	PositionRessource position_;

public:
	Ressource(int id,
			  TypeRessource type,
			  int capacite,
			  std::string nom,
			  PermissionsRessource permissions,
			  PositionRessource position = {});

	int id() const { return id_; }
	TypeRessource type() const { return type_; }
	int capacite() const { return capacite_; }
	const std::string &nom() const { return nom_; }
	const PermissionsRessource &permissions() const { return permissions_; }
	const PositionRessource &position() const { return position_; }

	bool autorise(ProcessKind usager) const;
};
