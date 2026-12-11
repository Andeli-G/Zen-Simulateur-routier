#include "Topologie.hpp"

#include <algorithm>
#include <stdexcept>
#include <string>

int Topologie::ajouter(TypeRessource type, int capacite, const std::string &nom,
				   PermissionsRessource permissions, PositionRessource position) {
	const int id = static_cast<int>(ressources_.size());
	ressources_.emplace_back(id, type, capacite, nom, permissions, position);
	successions_.emplace_back();
	conflits_.emplace_back();
	return id;
}

void Topologie::lier(int depart, int arrivee) {
	if (depart < 0 || arrivee < 0 || depart >= nombreRessources() || arrivee >= nombreRessources() || depart == arrivee)
		throw std::invalid_argument("Succession de ressources invalide.");
	auto &voisins = successions_[static_cast<size_t>(depart)];
	if (std::find(voisins.begin(), voisins.end(), arrivee) == voisins.end())
		voisins.push_back(arrivee);
}

void Topologie::mettreEnConflit(int a, int b) {
	if (a < 0 || b < 0 || a >= nombreRessources() || b >= nombreRessources() || a == b)
		throw std::invalid_argument("Conflit de ressources invalide.");
	auto ajouterUnique = [](std::vector<int> &liste, int id) {
		if (std::find(liste.begin(), liste.end(), id) == liste.end()) liste.push_back(id);
	};
	ajouterUnique(conflits_[static_cast<size_t>(a)], b);
	ajouterUnique(conflits_[static_cast<size_t>(b)], a);
}

Topologie::Topologie() {
	const PermissionsRessource vehicule{true, false};
	const PermissionsRessource pieton{false, true};
	const PermissionsRessource partageConflit{true, true};

	for (int voie = 0; voie < kNombreVoiesAnneau; ++voie) {
		for (int secteur = 0; secteur < kBlocsParVoieAnneau; ++secteur) {
			PositionRessource pos{};
			pos.voie = voie;
			pos.segment = secteur;
			anneau_[voie][secteur] = ajouter(TypeRessource::BlocAnneau, 1,
				(voie == 0 ? "Anneau extérieur " : "Anneau intérieur ") + std::to_string(secteur + 1), vehicule, pos);
		}
	}

	for (int voie = 0; voie < kNombreVoiesAnneau; ++voie) {
		for (int secteur = 0; secteur < kBlocsParVoieAnneau; ++secteur) {
			// L'indice augmente dans le sens horaire sur l'écran (axe Y vers le bas).
			// La circulation à droite du rapport est antihoraire : l'indice décroît.
			const int prochain = (secteur + kBlocsParVoieAnneau - 1) % kBlocsParVoieAnneau;
			lier(anneau_[voie][secteur], anneau_[voie][prochain]);
		}
	}

	for (int branche = 0; branche < kNombreBranches; ++branche) {
		const int secteur = kSecteursBranches[branche];
		PositionRessource pos{};
		pos.branche = branche;
		pos.voie = 0;
		pos.segment = 0;
		pos.pointInsertion = true;
		insertions_[branche] = ajouter(TypeRessource::ZoneConflit, 1, "Insertion branche " + std::to_string(branche + 1), partageConflit, pos);
		pos.pointInsertion = false;
		pos.passagePieton = branche;
		passagesPietons_[branche] = ajouter(TypeRessource::PassagePieton, 8, "Passage piéton " + std::to_string(branche + 1), pieton, pos);
		for (int voie = 0; voie < 2; ++voie) {
			pos.voie = voie;
			pos.segment = 0;
			entrees_[branche][voie] = ajouter(TypeRessource::VoieAcces, 1,
				"Entrée branche " + std::to_string(branche + 1) + " voie " + std::to_string(voie + 1), vehicule, pos);
			entreesPassageVehicule_[branche][voie] = ajouter(TypeRessource::EntreePassagePieton, 1,
				"Zone véhicule avant passage branche " + std::to_string(branche + 1) + " voie " + std::to_string(voie + 1), vehicule, pos);
			pos.segment = 1;
			sortiesPassageVehicule_[branche][voie] = ajouter(TypeRessource::SortiePassagePieton, 1,
				"Zone véhicule après passage branche " + std::to_string(branche + 1) + " voie " + std::to_string(voie + 1), vehicule, pos);
			pos.segment = 2;
			sorties_[branche][voie] = ajouter(TypeRessource::VoieSortie, 1,
				"Sortie branche " + std::to_string(branche + 1) + " voie " + std::to_string(voie + 1), vehicule, pos);
		}
		pos.segment = 0;
		pos.voie = -1;
		trottoirs_[branche][0] = ajouter(TypeRessource::Trottoir, 2,
			"Trottoir approche " + std::to_string(branche + 1), pieton, pos);
		pos.segment = 1;
		trottoirs_[branche][1] = ajouter(TypeRessource::Trottoir, 2,
			"Trottoir sortie " + std::to_string(branche + 1), pieton, pos);

		lier(insertions_[branche], anneau_[0][secteur]);
		lier(trottoirs_[branche][0], passagesPietons_[branche]);
		lier(passagesPietons_[branche], trottoirs_[branche][1]);
		for (int voie = 0; voie < 2; ++voie) {
			lier(entrees_[branche][voie], entreesPassageVehicule_[branche][voie]);
			lier(entreesPassageVehicule_[branche][voie], insertions_[branche]);
			lier(anneau_[0][(secteur + 1) % kBlocsParVoieAnneau], sortiesPassageVehicule_[branche][voie]);
			lier(sortiesPassageVehicule_[branche][voie], sorties_[branche][voie]);
			mettreEnConflit(entreesPassageVehicule_[branche][voie], passagesPietons_[branche]);
			mettreEnConflit(sortiesPassageVehicule_[branche][voie], passagesPietons_[branche]);
		}
	}

	// Une insertion ne peut pas se faire simultanément sur deux branches
	// adjacentes de la zone centrale simplifiée.
	for (int branche = 0; branche < kNombreBranches; ++branche)
		mettreEnConflit(insertions_[branche], insertions_[(branche + 1) % kNombreBranches]);
}

const Ressource &Topologie::ressource(int id) const {
	if (id < 0 || id >= nombreRessources()) throw std::out_of_range("Identifiant de ressource invalide.");
	return ressources_[static_cast<size_t>(id)];
}

const std::vector<int> &Topologie::suivantes(int id) const {
	if (id < 0 || id >= nombreRessources()) throw std::out_of_range("Identifiant de ressource invalide.");
	return successions_[static_cast<size_t>(id)];
}

const std::vector<int> &Topologie::enConflitAvec(int id) const {
	if (id < 0 || id >= nombreRessources()) throw std::out_of_range("Identifiant de ressource invalide.");
	return conflits_[static_cast<size_t>(id)];
}

int Topologie::blocAnneau(int voie, int secteur) const {
	if (voie < 0 || voie >= kNombreVoiesAnneau || secteur < 0 || secteur >= kBlocsParVoieAnneau) throw std::out_of_range("Bloc d'anneau invalide.");
	return anneau_[voie][secteur];
}

std::vector<int> Topologie::itineraire(int brancheEntree, int brancheSortie,
									 int toursSupplementaires) const {
	if (brancheEntree < 0 || brancheEntree >= kNombreBranches ||
		brancheSortie < 0 || brancheSortie >= kNombreBranches ||
		toursSupplementaires < 0)
		throw std::out_of_range("Branche ou nombre de tours invalide.");

	const int depart = kSecteursBranches[brancheEntree];
	const int arrivee = kSecteursBranches[brancheSortie];
	int blocsAvantSortie = (depart - arrivee + kBlocsParVoieAnneau) % kBlocsParVoieAnneau;
	// Même branche en entrée et en sortie signifie un tour complet minimum.
	if (blocsAvantSortie == 0)
		blocsAvantSortie = kBlocsParVoieAnneau;
	blocsAvantSortie += toursSupplementaires * kBlocsParVoieAnneau;

	std::vector<int> resultat;
	resultat.reserve(static_cast<size_t>(blocsAvantSortie));
	for (int pas = 0; pas < blocsAvantSortie; ++pas) {
		const int secteur = (depart - pas % kBlocsParVoieAnneau +
			kBlocsParVoieAnneau) % kBlocsParVoieAnneau;
		resultat.push_back(anneau_[0][secteur]);
	}
	return resultat;
}

int Topologie::entree(int branche, int voie) const {
	if (branche < 0 || branche >= kNombreBranches || voie < 0 || voie >= 2) throw std::out_of_range("Branche ou voie invalide.");
	return entrees_[branche][voie];
}

int Topologie::insertion(int branche) const {
	if (branche < 0 || branche >= kNombreBranches) throw std::out_of_range("Branche invalide.");
	return insertions_[branche];
}

int Topologie::sortie(int branche, int voie) const {
	if (branche < 0 || branche >= kNombreBranches || voie < 0 || voie >= 2) throw std::out_of_range("Branche ou voie invalide.");
	return sorties_[branche][voie];
}

int Topologie::passagePieton(int branche) const {
	if (branche < 0 || branche >= kNombreBranches) throw std::out_of_range("Branche invalide.");
	return passagesPietons_[branche];
}

int Topologie::entreePassageVehicule(int branche, int voie) const {
	if (branche < 0 || branche >= kNombreBranches || voie < 0 || voie >= 2) throw std::out_of_range("Branche ou voie invalide.");
	return entreesPassageVehicule_[branche][voie];
}

int Topologie::sortiePassageVehicule(int branche, int voie) const {
	if (branche < 0 || branche >= kNombreBranches || voie < 0 || voie >= 2) throw std::out_of_range("Branche ou voie invalide.");
	return sortiesPassageVehicule_[branche][voie];
}

int Topologie::trottoir(int branche, int cote) const {
	if (branche < 0 || branche >= kNombreBranches || cote < 0 || cote >= 2) throw std::out_of_range("Section de trottoir invalide.");
	return trottoirs_[branche][cote];
}

bool Topologie::verifier() const {
	for (int id = 0; id < nombreRessources(); ++id) {
		for (int suivant : successions_[static_cast<size_t>(id)]) {
			if (suivant == id || suivant < 0 || suivant >= nombreRessources()) return false;
		}
		for (int conflit : conflits_[static_cast<size_t>(id)]) {
			if (conflit == id || conflit < 0 || conflit >= nombreRessources()) return false;
			const auto &retour = conflits_[static_cast<size_t>(conflit)];
			if (std::find(retour.begin(), retour.end(), id) == retour.end()) return false;
		}
	}

	// Vérifie les 16 couples de branches et la règle de nouveau tour.
	for (int origine = 0; origine < kNombreBranches; ++origine) {
		for (int destination = 0; destination < kNombreBranches; ++destination) {
			const std::vector<int> chemin = itineraire(origine, destination);
			const std::vector<int> cheminApresUnReport = itineraire(origine, destination, 1);
			int nombreBlocsAttendu = (kSecteursBranches[origine] - kSecteursBranches[destination] +
				kBlocsParVoieAnneau) % kBlocsParVoieAnneau;
			if (nombreBlocsAttendu == 0)
				nombreBlocsAttendu = kBlocsParVoieAnneau;
			if (static_cast<int>(chemin.size()) != nombreBlocsAttendu ||
				cheminApresUnReport.size() != chemin.size() + kBlocsParVoieAnneau)
				return false;

			for (size_t pas = 0; pas < cheminApresUnReport.size(); ++pas) {
				const int secteurAttendu = (kSecteursBranches[origine] -
					static_cast<int>(pas % kBlocsParVoieAnneau) +
					kBlocsParVoieAnneau) % kBlocsParVoieAnneau;
				const Ressource &bloc = ressource(cheminApresUnReport[pas]);
				if (bloc.type() != TypeRessource::BlocAnneau || bloc.position().voie != 0 ||
					bloc.position().segment != secteurAttendu)
					return false;
			}
		}
	}
	return true;
}
