#pragma once

#include "Ressource.hpp"
#include <vector>

// Graphe logique distinct de l'image SVG : ressources, successions dirigées
// et conflits symétriques entre zones.
class Topologie {
public:
	static constexpr int kNombreVoiesAnneau = 2;
	static constexpr int kBlocsParVoieAnneau = 15;
	static constexpr int kBlocsParCoteTrottoir = 3;
	static constexpr int kNombreBranches = 4;
	// Ordre des branches : Nord, Est, Sud, Ouest. Les voies sont indexées à partir de 0.
	inline static constexpr int kSecteursBranches[kNombreBranches] = {0, 4, 8, 11};

private:
	std::vector<Ressource> ressources_;
	std::vector<std::vector<int>> successions_;
	std::vector<std::vector<int>> conflits_;
	int anneau_[kNombreVoiesAnneau][kBlocsParVoieAnneau]{};
	int entrees_[kNombreBranches][2]{};
	int insertions_[kNombreBranches][2]{};
	int sorties_[kNombreBranches][2]{};
	int passagesPietons_[kNombreBranches]{};
	int entreesPassageVehicule_[kNombreBranches][2]{};
	int sortiesPassageVehicule_[kNombreBranches][2]{};
	int trottoirs_[kNombreBranches][2][kBlocsParCoteTrottoir]{};
	int entreesTrottoir_[kNombreBranches][2]{};
	int sortiesTrottoir_[kNombreBranches][2]{};

	int ajouter(TypeRessource type, int capacite, const std::string &nom,
			 PermissionsRessource permissions, PositionRessource position = {});
	void lier(int depart, int arrivee);
	void mettreEnConflit(int a, int b);

public:
	Topologie();

	const std::vector<Ressource> &ressources() const { return ressources_; }
	const Ressource &ressource(int id) const;
	const std::vector<int> &suivantes(int id) const;
	const std::vector<int> &enConflitAvec(int id) const;
	static int voieEntreeAutorisee(int branche);
	static int voieSortieAutorisee(int branche);
	int blocAnneau(int voie, int secteur) const;
	// Retourne les blocs parcourus sur la voie extérieure avant d'atteindre
	// la sortie demandée. Un tour supplémentaire représente une sortie
	// demandée mais indisponible lors du passage précédent.
	std::vector<int> itineraire(int brancheEntree, int brancheSortie,
							 int toursSupplementaires = 0) const;
	int entree(int branche, int voie) const;
	int insertion(int branche, int voie) const;
	int sortie(int branche, int voie) const;
	int passagePieton(int branche) const;
	int entreePassageVehicule(int branche, int voie) const;
	int sortiePassageVehicule(int branche, int voie) const;
	int entreeTrottoir(int branche, int cote) const;
	int sortieTrottoir(int branche, int cote) const;
	int trottoir(int branche, int cote) const;
	int blocTrottoir(int branche, int cote, int bloc) const;
	int nombreRessources() const { return static_cast<int>(ressources_.size()); }
	bool verifier() const;
};
