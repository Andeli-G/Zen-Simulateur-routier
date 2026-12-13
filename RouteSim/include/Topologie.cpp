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
		pos.passagePieton = branche;
		passagesPietons_[branche] = ajouter(TypeRessource::PassagePieton, 8, "Passage piéton " + std::to_string(branche + 1), pieton, pos);
		for (int voie = 0; voie < 2; ++voie) {
			pos.voie = voie;
			pos.pointInsertion = true;
			insertions_[branche][voie] = ajouter(TypeRessource::ZoneConflit, 1,
				"Conflit insertion branche " + std::to_string(branche + 1) +
					" voie " + std::to_string(voie + 1), partageConflit, pos);
			pos.pointInsertion = false;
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
		for (int cote = 0; cote < 2; ++cote) {
			pos.voie = cote;
			const std::string nomCote = cote == 0 ? "gauche " : "droite ";
			for (int bloc = 0; bloc < kBlocsParCoteTrottoir; ++bloc) {
				pos.segment = bloc;
				trottoirs_[branche][cote][bloc] = ajouter(
					TypeRessource::Trottoir, 2,
					"Trottoir côté " + nomCote + std::to_string(branche + 1) +
						" bloc " +
						std::to_string(bloc + 1), pieton, pos);
			}
		}
		for (int cote = 0; cote < 2; ++cote) {
			pos.voie = cote;
			pos.segment = 0;
			const std::string nomCote = cote == 0 ? "gauche " : "droite ";
			entreesTrottoir_[branche][cote] = ajouter(
				TypeRessource::EntreeTrottoir, 2,
				"Entrée trottoir côté " + nomCote +
					std::to_string(branche + 1), pieton, pos);
			pos.segment = kBlocsParCoteTrottoir + 1;
			sortiesTrottoir_[branche][cote] = ajouter(
				TypeRessource::SortieTrottoir, 2,
				"Sortie trottoir côté " + nomCote +
					std::to_string(branche + 1), pieton, pos);
		}

		for (int voie = 0; voie < 2; ++voie) {
			lier(insertions_[branche][voie], anneau_[voie][secteur]);
			mettreEnConflit(insertions_[branche][voie], anneau_[voie][secteur]);
		}
		for (int cote = 0; cote < 2; ++cote) {
			lier(passagesPietons_[branche],
				 entreesTrottoir_[branche][cote]);
			lier(entreesTrottoir_[branche][cote],
				 passagesPietons_[branche]);
			lier(entreesTrottoir_[branche][cote],
				 trottoirs_[branche][cote][0]);
			lier(trottoirs_[branche][cote][0],
				 entreesTrottoir_[branche][cote]);
			lier(trottoirs_[branche][cote]
				[kBlocsParCoteTrottoir - 1],
				 sortiesTrottoir_[branche][cote]);
			lier(sortiesTrottoir_[branche][cote],
				 trottoirs_[branche][cote]
					[kBlocsParCoteTrottoir - 1]);
			for (int bloc = 0; bloc + 1 < kBlocsParCoteTrottoir; ++bloc) {
				lier(trottoirs_[branche][cote][bloc],
					 trottoirs_[branche][cote][bloc + 1]);
				lier(trottoirs_[branche][cote][bloc + 1],
					 trottoirs_[branche][cote][bloc]);
			}
		}
		for (int voie = 0; voie < 2; ++voie) {
			lier(entrees_[branche][voie], entreesPassageVehicule_[branche][voie]);
			lier(entreesPassageVehicule_[branche][voie], insertions_[branche][voie]);
			lier(anneau_[0][(secteur + 1) % kBlocsParVoieAnneau], sortiesPassageVehicule_[branche][voie]);
			lier(sortiesPassageVehicule_[branche][voie], sorties_[branche][voie]);
			mettreEnConflit(entreesPassageVehicule_[branche][voie], passagesPietons_[branche]);
			mettreEnConflit(sortiesPassageVehicule_[branche][voie], passagesPietons_[branche]);
		}
	}

	for (int branche = 0; branche < kNombreBranches; ++branche) {
		const int suivante = (branche + 1) % kNombreBranches;
		for (int voie = 0; voie < 2; ++voie)
			for (int autreVoie = 0; autreVoie < 2; ++autreVoie)
				mettreEnConflit(insertions_[branche][voie],
								insertions_[suivante][autreVoie]);
	}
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

int Topologie::voieEntreeAutorisee(int branche) {
	if (branche < 0 || branche >= kNombreBranches)
		throw std::out_of_range("Branche invalide.");
	return branche < 2 ? 0 : 1;
}

int Topologie::voieSortieAutorisee(int branche) {
	if (branche < 0 || branche >= kNombreBranches)
		throw std::out_of_range("Branche invalide.");
	return branche < 2 ? 1 : 0;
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

int Topologie::insertion(int branche, int voie) const {
	if (branche < 0 || branche >= kNombreBranches || voie < 0 || voie >= 2)
		throw std::out_of_range("Branche ou voie invalide.");
	return insertions_[branche][voie];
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

int Topologie::entreeTrottoir(int branche, int cote) const {
	if (branche < 0 || branche >= kNombreBranches || cote < 0 || cote >= 2)
		throw std::out_of_range("Branche de trottoir invalide.");
	return entreesTrottoir_[branche][cote];
}

int Topologie::sortieTrottoir(int branche, int cote) const {
	if (branche < 0 || branche >= kNombreBranches || cote < 0 || cote >= 2)
		throw std::out_of_range("Branche de trottoir invalide.");
	return sortiesTrottoir_[branche][cote];
}

int Topologie::trottoir(int branche, int cote) const {
	if (branche < 0 || branche >= kNombreBranches || cote < 0 || cote >= 2) throw std::out_of_range("Section de trottoir invalide.");
	return trottoirs_[branche][cote][kBlocsParCoteTrottoir - 1];
}

int Topologie::blocTrottoir(int branche, int cote, int bloc) const {
	if (branche < 0 || branche >= kNombreBranches || cote < 0 || cote >= 2 ||
		bloc < 0 || bloc >= kBlocsParCoteTrottoir)
		throw std::out_of_range("Bloc de trottoir invalide.");
	return trottoirs_[branche][cote][bloc];
}

bool Topologie::verifier() const {
	if (nombreRessources() !=
		kNombreVoiesAnneau * kBlocsParVoieAnneau + kNombreBranches * 21)
		return false;
	auto estLie = [&](int depart, int arrivee) {
		const auto &voisins = suivantes(depart);
		return std::find(voisins.begin(), voisins.end(), arrivee) !=
			voisins.end();
	};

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

	for (int branche = 0; branche < kNombreBranches; ++branche) {
		for (int cote = 0; cote < 2; ++cote) {
			const int entree = entreesTrottoir_[branche][cote];
			const int sortie = sortiesTrottoir_[branche][cote];
			const int premierBloc = trottoirs_[branche][cote][0];
			const int dernierBloc =
				trottoirs_[branche][cote][kBlocsParCoteTrottoir - 1];
			if (ressource(entree).type() != TypeRessource::EntreeTrottoir ||
				ressource(sortie).type() != TypeRessource::SortieTrottoir ||
				!ressource(entree).permissions().pietons ||
				!ressource(sortie).permissions().pietons ||
				!estLie(passagesPietons_[branche], entree) ||
				!estLie(entree, passagesPietons_[branche]) ||
				!estLie(entree, premierBloc) ||
				!estLie(premierBloc, entree) ||
				!estLie(dernierBloc, sortie) ||
				!estLie(sortie, dernierBloc))
				return false;
		}
		for (int voie = 0; voie < 2; ++voie) {
			if (ressource(insertions_[branche][voie]).type() !=
					TypeRessource::ZoneConflit ||
				std::find(suivantes(insertions_[branche][voie]).begin(),
						  suivantes(insertions_[branche][voie]).end(),
						  anneau_[voie][kSecteursBranches[branche]]) ==
					suivantes(insertions_[branche][voie]).end())
				return false;
		}
		for (int bloc = 0; bloc < kBlocsParCoteTrottoir; ++bloc) {
			if (ressource(trottoirs_[branche][0][bloc]).type() !=
					TypeRessource::Trottoir ||
				ressource(trottoirs_[branche][1][bloc]).type() !=
					TypeRessource::Trottoir ||
				!ressource(trottoirs_[branche][0][bloc]).permissions().pietons ||
				!ressource(trottoirs_[branche][1][bloc]).permissions().pietons)
				return false;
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
