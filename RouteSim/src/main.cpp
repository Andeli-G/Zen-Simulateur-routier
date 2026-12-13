#include "GenerateurTrafic.hpp"
#include "OrientationVehicule.hpp"
#include "PDestrian.hpp"
#include "PlacementManuel.hpp"
#include "Topologie.hpp"
#include "vehicle.hpp"

#include "NKWindow/NKWindow.h"
#include "NKWindow/NKMain.h"
#include "NKWindow/Core/NkWindowConfig.h"
#include "NKWindow/Core/NkWESystem.h"
#include "NKEvent/NkKeyboardEvent.h"
#include "NKEvent/NkMouseEvent.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKCanvas/Core/NkContextDesc.h"
#include "NKCanvas/Core/NkGraphicsApi.h"
#include "NKCanvas/Renderer/Targets/NkRenderWindow.h"
#include "NKCanvas/Renderer/Resources/NkFont.h"
#include "NKCanvas/Renderer/Resources/NkSprite.h"
#include "NKCanvas/Renderer/Resources/NkTexture.h"
#include "NKFont/Embedded/NkFontEmbedded.h"
#include "NKMath/NkAngle.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <iostream>
#include <string>
#include <thread>
#include <unordered_map>

using namespace nkentseu;
using namespace nkentseu::renderer;

namespace {
constexpr float kLargeurVue = 1280.f;
constexpr float kHauteurVue = 720.f;
constexpr float kPi = 3.14159265358979323846f;
constexpr float kCentreCarteX = 630.f;
constexpr float kCentreCarteY = 360.f;

const char *nomBranche(int branche) {
	constexpr const char *noms[] = {"Nord", "Est", "Sud", "Ouest"};
	return noms[branche];
}

const char *nomVehicule(VehicleType type) {
	switch (type) {
	case VehicleType::Bus: return "Bus";
	case VehicleType::Truck: return "Camion";
	case VehicleType::Motorcycle: return "Moto";
	default: return "Voiture";
	}
}

NkVec2f positionRessource(const Ressource &ressource) {
	const PositionRessource &position = ressource.position();
	if (ressource.type() == TypeRessource::BlocAnneau) {
		const float angle = (-90.f + 360.f * position.segment /
			static_cast<float>(Topologie::kBlocsParVoieAnneau)) * kPi / 180.f;
		const float rayon = position.voie == 0 ? 128.f : 82.f;
		return {kCentreCarteX + std::cos(angle) * rayon,
				kCentreCarteY + std::sin(angle) * rayon};
	}

	if (position.branche < 0 || position.branche >= Topologie::kNombreBranches)
		return {kCentreCarteX, kCentreCarteY};

	const float angle = (-90.f + 90.f * position.branche) * kPi / 180.f;
	const float ux = std::cos(angle);
	const float uy = std::sin(angle);
	const float px = -uy;
	const float py = ux;
	const bool voieCoteNegatif = position.branche < 2
		? position.voie == 0
		: position.voie == 1;
	const float sensVoie = voieCoteNegatif ? -1.f : 1.f;
	float rayon = 0.f;
	float decalageLateral = 0.f;

	switch (ressource.type()) {
	case TypeRessource::ZoneConflit:
		rayon = 155.f;
		decalageLateral = sensVoie * 10.f;
		break;
	case TypeRessource::PassagePieton:
		rayon = 195.f;
		break;
	case TypeRessource::EntreePassagePieton:
		rayon = 230.f;
		decalageLateral = sensVoie * 12.f;
		break;
	case TypeRessource::SortiePassagePieton:
		rayon = 258.f;
		decalageLateral = sensVoie * 12.f;
		break;
	case TypeRessource::VoieAcces:
		rayon = 282.f;
		decalageLateral = sensVoie * 12.f;
		break;
	case TypeRessource::VoieSortie:
		rayon = 282.f;
		decalageLateral = sensVoie * 12.f;
		break;
	case TypeRessource::Trottoir:
		rayon = 230.f + 14.f * position.segment;
		decalageLateral = position.voie == 0 ? -62.f : 62.f;
		break;
	case TypeRessource::EntreeTrottoir:
		rayon = 212.f;
		decalageLateral = position.voie == 0 ? -62.f : 62.f;
		break;
	case TypeRessource::SortieTrottoir:
		rayon = 272.f;
		decalageLateral = position.voie == 0 ? -62.f : 62.f;
		break;
	case TypeRessource::BlocAnneau:
		break;
	}

	return {kCentreCarteX + ux * rayon + px * decalageLateral,
			kCentreCarteY + uy * rayon + py * decalageLateral};
}

NkColor2D couleurRessource(const Ressource &ressource, bool surItineraire) {
	switch (ressource.type()) {
	case TypeRessource::BlocAnneau:
		if (ressource.position().voie == 1)
			return {40, 133, 255, 255};
		return surItineraire ? NkColor2D{255, 37, 199, 255}
							 : NkColor2D{194, 75, 181, 255};
	case TypeRessource::VoieAcces:
	case TypeRessource::Trottoir:
	case TypeRessource::EntreeTrottoir:
	case TypeRessource::SortieTrottoir:
		return {45, 205, 115, 255};
	case TypeRessource::VoieSortie:
	case TypeRessource::EntreePassagePieton:
	case TypeRessource::SortiePassagePieton:
		return {255, 139, 38, 255};
	case TypeRessource::ZoneConflit:
		return {255, 205, 38, 255};
	case TypeRessource::PassagePieton:
		return {32, 218, 222, 255};
	}
	return NkColor2D::White;
}

void dessinerTexte(NkRenderWindow &target, const renderer::NkFont &font, bool policeChargee,
				   const char *texte, float x, float y, uint32 taille, NkColor2D couleur) {
	if (!policeChargee)
		return;
	NkText dessin(font, texte, taille);
	dessin.SetFillColor(couleur);
	dessin.SetPosition({x, y});
	target.Draw(static_cast<NkDrawable &>(dessin));
}

void dessinerBoutonBase(NkRenderWindow &target, NkRenderer2D &renderer,
						const renderer::NkFont &font, bool policeChargee,
						NkRect2f rectangle, const char *texte, bool selectionne,
						bool survole) {
	const NkColor2D fond = survole ? NkColor2D{255, 199, 215, 245}
		: selectionne ? NkColor2D{245, 170, 191, 230}
					  : NkColor2D{255, 232, 238, 220};
	const NkColor2D bord = survole ? NkColor2D{199, 82, 119, 255}
		: selectionne ? NkColor2D{218, 112, 145, 255}
					  : NkColor2D{232, 173, 190, 255};
	renderer.DrawFilledRect(rectangle, fond);
	renderer.DrawRectOutline(rectangle, bord, (selectionne || survole) ? 2.f : 1.f);
	dessinerTexte(target, font, policeChargee, texte, rectangle.left + 8.f,
				  rectangle.top + 6.f, 14u, NkColor2D{92, 58, 68, 255});
}

void dessinerRessources(NkRenderer2D &renderer, const Topologie &topologie,
						int brancheEntree, int brancheSortie,
						int ressourceSelectionnee) {
	std::array<bool, Topologie::kBlocsParVoieAnneau> chemin{};
	for (int id : topologie.itineraire(brancheEntree, brancheSortie)) {
		const PositionRessource &position = topologie.ressource(id).position();
		if (position.voie == 0 && position.segment >= 0 &&
			position.segment < Topologie::kBlocsParVoieAnneau)
			chemin[static_cast<std::size_t>(position.segment)] = true;
	}

	for (const Ressource &ressource : topologie.ressources()) {
		const bool surItineraire = ressource.type() == TypeRessource::BlocAnneau &&
			ressource.position().voie == 0 &&
			chemin[static_cast<std::size_t>(ressource.position().segment)];
		const NkVec2f point = positionRessource(ressource);
		if (ressource.id() == ressourceSelectionnee)
			renderer.DrawFilledCircle(point, 11.f, NkColor2D{255, 255, 255, 235});
		const float rayon = ressource.type() == TypeRessource::BlocAnneau ? 4.5f : 7.f;
		renderer.DrawFilledCircle(point, rayon, couleurRessource(ressource, surItineraire));
	}
}

int ressourceChoisie(const Topologie &topologie, bool modePieton,
					 int brancheEntree, int voieEntree, int branchePieton,
					 int choixPieton) {
	if (!modePieton)
		return topologie.entree(brancheEntree, voieEntree);
	if (choixPieton == 0)
		return topologie.passagePieton(branchePieton);
	return topologie.trottoir(branchePieton, choixPieton - 1);
}

void dessinerUsagers(NkRenderWindow &target, const Topologie &topologie,
					 const PlacementManuel &placement,
					 NkSprite &voiture, NkSprite &bus, NkSprite &camion,
					 NkSprite &moto, NkSprite &pieton) {
	std::unordered_map<int, int> emplacements;
	for (const UsagerPlace &usager : placement.usagers()) {
		if (!usager.entite)
			continue;
		const int ressourceDestination = usager.ressourceId >= 0
			? usager.ressourceId : usager.ressourcePrecedenteId;
		const int ressourceDepart = usager.ressourcePrecedenteId >= 0
			? usager.ressourcePrecedenteId : ressourceDestination;
		const Ressource &depart = topologie.ressource(ressourceDepart);
		const Ressource &destination = topologie.ressource(ressourceDestination);
		const int rang = emplacements[ressourceDestination]++;
		NkVec2f pointDepart = positionRessource(depart);
		NkVec2f pointArrivee = positionRessource(destination);
		if (usager.sortieEnCours) {
			const PositionRessource &position = depart.position();
			const float angle = (-90.f + 90.f * position.branche) *
				kPi / 180.f;
			pointArrivee.x += std::cos(angle) * 18.f;
			pointArrivee.y += std::sin(angle) * 18.f;
		}

		NkVec2f point = pointArrivee;
		const bool deplacementCirculaire =
			depart.type() == TypeRessource::BlocAnneau &&
			destination.type() == TypeRessource::BlocAnneau &&
			depart.position().voie == destination.position().voie &&
			(depart.position().segment + Topologie::kBlocsParVoieAnneau - 1) %
				Topologie::kBlocsParVoieAnneau ==
				destination.position().segment;
		if (usager.ressourcePrecedenteId >= 0) {
			if (deplacementCirculaire) {
				float indiceBloc = static_cast<float>(depart.position().segment) -
					usager.progression;
				if (indiceBloc < 0.f)
					indiceBloc +=
						static_cast<float>(Topologie::kBlocsParVoieAnneau);
				const float angle = (-90.f + 360.f * indiceBloc /
					static_cast<float>(Topologie::kBlocsParVoieAnneau)) *
					kPi / 180.f;
				const float rayon = depart.position().voie == 0 ? 128.f : 82.f;
				point = {kCentreCarteX + std::cos(angle) * rayon,
						 kCentreCarteY + std::sin(angle) * rayon};
			} else {
				point.x = pointDepart.x +
					(pointArrivee.x - pointDepart.x) * usager.progression;
				point.y = pointDepart.y +
					(pointArrivee.y - pointDepart.y) * usager.progression;
			}
		}
		const PositionRessource &position = destination.position();
		const float directionX = pointArrivee.x - pointDepart.x;
		const float directionY = pointArrivee.y - pointDepart.y;
		const float angleDeplacement = std::atan2(directionY, directionX) *
			180.f / kPi + 90.f;

		if (usager.entite->getKind() == ProcessKind::Pedestrian) {
			if (destination.type() == TypeRessource::PassagePieton) {
				const float angle = (-90.f + 90.f * position.branche) * kPi / 180.f;
				point.x += -std::sin(angle) * (static_cast<float>(rang) - 3.5f) * 7.f;
				point.y += std::cos(angle) * (static_cast<float>(rang) - 3.5f) * 7.f;
			} else {
				point.x += static_cast<float>(rang % 2) * 14.f - 7.f;
			}
			pieton.SetPosition(point);
			pieton.SetRotation(math::NkAngle(
				usager.ressourcePrecedenteId >= 0
					? angleDeplacement
					: (position.branche % 2 == 0 ? 0.f : 90.f)));
			target.Draw(static_cast<const NkDrawable &>(pieton));
			continue;
		}

		const auto *vehicule = dynamic_cast<const Vehicle *>(usager.entite.get());
		if (!vehicule)
			continue;
		NkSprite *sprite = &voiture;
		switch (vehicule->getType()) {
		case VehicleType::Bus: sprite = &bus; break;
		case VehicleType::Truck: sprite = &camion; break;
		case VehicleType::Motorcycle: sprite = &moto; break;
		default: break;
		}

		float angleVehicule =
			OrientationVehicule::ressourceDegres(destination);
		if (usager.ressourcePrecedenteId >= 0) {
			if (deplacementCirculaire) {
				float indiceBloc = static_cast<float>(depart.position().segment) -
					usager.progression;
				if (indiceBloc < 0.f)
					indiceBloc +=
						static_cast<float>(Topologie::kBlocsParVoieAnneau);
				angleVehicule =
					OrientationVehicule::anneauDegres(indiceBloc);
			} else {
				angleVehicule = OrientationVehicule::interpolerDegres(
					OrientationVehicule::ressourceDegres(depart),
					OrientationVehicule::ressourceDegres(destination),
					usager.progression);
			}
		}
		sprite->SetPosition(point);
		sprite->SetRotation(math::NkAngle(angleVehicule));
		target.Draw(static_cast<const NkDrawable &>(*sprite));
	}
}

const char *messagePlacement(ResultatPlacement resultat) {
	switch (resultat) {
	case ResultatPlacement::Reussi: return "Usager place";
	case ResultatPlacement::CapaciteAtteinte: return "Ressource pleine";
	case ResultatPlacement::PermissionRefusee: return "Placement non autorise";
	case ResultatPlacement::VoieIncoherente: return "Voie non autorisee pour cette branche";
	}
	return "Placement impossible";
}
} // namespace

int nkmain(const NkEntryState &) {
	NkWindowConfig config;
	config.title = "RouteSim — Circulation normale";
	config.width = static_cast<uint32>(kLargeurVue);
	config.height = static_cast<uint32>(kHauteurVue);
	config.resizable = true;
	config.minWidth = 800;
	config.minHeight = 450;

	NkWindow window;
	if (!window.Create(config)) {
		std::cerr << "Création de la fenêtre échouée : "
				  << window.GetLastError().ToString().CStr() << '\n';
		return 1;
	}

	{
		NkContextDesc context;
		context.api = NkGraphicsApi::NK_GFX_API_OPENGL;

		NkRenderWindow target(window, context);
		if (!target.IsValid()) {
			std::cerr << "Initialisation de la cible de rendu échouée\n";
			window.Close();
			return 2;
		}
		target.SetResizePolicy(NkResizePolicy::NK_FIT_LETTERBOX,
							   NkVec2f{kLargeurVue, kHauteurVue});

		Topologie topologie;
		if (!topologie.verifier()) {
			std::cerr << "La topologie du giratoire est invalide\n";
			return 4;
		}
		PlacementManuel placement(topologie);
		GenerateurTrafic generateur(placement);

		bool running = true;
		bool glissementDebit = false;
		bool modePieton = false;
		int moduleActif = 0;
		int brancheEntree = 0;
		int brancheSortie = 1;
		int branchePieton = 0;
		int choixPieton = 0;
		int typeVehiculeSelectionne = 0;
		NkVec2f positionSourisVue{-1.f, -1.f};
		std::string statut = "Pret a placer les usagers";
		auto &events = NkEvents();
		events.AddEventCallback<NkWindowCloseEvent>(
			[&](NkWindowCloseEvent *) { running = false; });
		events.AddEventCallback<NkWindowResizeEvent>([&](NkWindowResizeEvent *event) {
			if (event->GetWidth() == 0 || event->GetHeight() == 0)
				return;
			if (!target.OnResize(event->GetWidth(), event->GetHeight())) {
				std::cerr << "Échec de redimensionnement de la cible de rendu ("
						  << event->GetWidth() << "x" << event->GetHeight() << ")\n";
				running = false;
			}
		});

		auto convertirPosition = [&](int x, int y) {
			const auto taille = window.GetSize();
			if (taille.x == 0 || taille.y == 0)
				return NkVec2f{-1.f, -1.f};
			const float echelle = std::min(
				static_cast<float>(taille.x) / kLargeurVue,
				static_cast<float>(taille.y) / kHauteurVue);
			const float largeurViewport = kLargeurVue * echelle;
			const float hauteurViewport = kHauteurVue * echelle;
			const float decalageX =
				(static_cast<float>(taille.x) - largeurViewport) * 0.5f;
			const float decalageY =
				(static_cast<float>(taille.y) - hauteurViewport) * 0.5f;
			return NkVec2f{
				(static_cast<float>(x) - decalageX) / echelle,
				(static_cast<float>(y) - decalageY) / echelle
			};
		};
		auto appliquerDebitDepuisX = [&](float x) {
			const float fraction = std::clamp((x - 30.f) / 240.f, 0.f, 1.f);
			const int debit = static_cast<int>(std::lround(
				fraction * static_cast<float>(GenerateurTrafic::kDebitMaximum)));
			if (debit != generateur.debit()) {
				generateur.definirDebit(debit);
				statut = debit == 0 ? "Arrivees automatiques en pause"
									: "Debit automatique regle";
			}
		};
		auto placerSelection = [&]() {
			if (modePieton) {
				const ResultatPlacement resultat = choixPieton == 0
					? placement.placerPietonPassage(branchePieton)
					: placement.placerPieton(branchePieton, choixPieton - 1);
				statut = messagePlacement(resultat);
				return;
			}

			constexpr VehicleType types[] = {
				VehicleType::Car, VehicleType::Bus,
				VehicleType::Truck, VehicleType::Motorcycle
			};
			const ResultatPlacement resultat = placement.placerVehicule(
				brancheEntree,
				Topologie::voieEntreeAutorisee(brancheEntree),
				types[typeVehiculeSelectionne], brancheSortie);
			statut = messagePlacement(resultat);
		};

		events.AddEventCallback<NkKeyPressEvent>([&](NkKeyPressEvent *event) {
			switch (event->GetKey()) {
			case NkKey::NK_V:
				modePieton = false;
				statut = "Mode placement vehicule";
				break;
			case NkKey::NK_P:
				modePieton = true;
				statut = "Mode placement pieton";
				break;
			case NkKey::NK_LEFT:
			case NkKey::NK_RIGHT: {
				const int pas = event->GetKey() == NkKey::NK_LEFT ? -1 : 1;
				int &branche = modePieton ? branchePieton : brancheEntree;
				branche = (branche + pas + Topologie::kNombreBranches) %
					Topologie::kNombreBranches;
				break;
			}
			case NkKey::NK_UP:
			case NkKey::NK_DOWN:
				if (modePieton) {
					const int pas = event->GetKey() == NkKey::NK_UP ? -1 : 1;
					choixPieton = (choixPieton + pas + 3) % 3;
				}
				break;
			case NkKey::NK_ENTER:
				placerSelection();
				break;
			case NkKey::NK_R:
				brancheSortie = (brancheSortie + 1) % Topologie::kNombreBranches;
				modePieton = false;
				break;
			default:
				break;
			}
		});

		events.AddEventCallback<NkMouseButtonPressEvent>([&](NkMouseButtonPressEvent *event) {
			if (!event->IsLeft())
				return;
			const NkVec2f position = convertirPosition(event->GetX(), event->GetY());
			positionSourisVue = position;
			const float x = position.x;
			const float y = position.y;
			auto dans = [&](float gauche, float haut, float largeur, float hauteur) {
				return x >= gauche && x <= gauche + largeur &&
					   y >= haut && y <= haut + hauteur;
			};

			if (dans(18.f, 552.f, 264.f, 36.f)) {
				glissementDebit = true;
				appliquerDebitDepuisX(x);
				return;
			}

			if (dans(980.f, 90.f, 280.f, 130.f)) {
				moduleActif = 0;
				statut = "Mode circulation normale actif";
				return;
			}
			if (dans(980.f, 260.f, 280.f, 130.f) ||
				dans(980.f, 430.f, 280.f, 130.f)) {
				statut = "Module disponible apres validation du mode normal";
				return;
			}

			if (dans(15.f, 103.f, 35.f, 34.f)) {
				typeVehiculeSelectionne = (typeVehiculeSelectionne + 3) % 4;
				modePieton = false;
			} else if (dans(50.f, 103.f, 200.f, 34.f)) {
				typeVehiculeSelectionne = (typeVehiculeSelectionne + 1) % 4;
				modePieton = false;
			} else if (dans(250.f, 103.f, 35.f, 34.f)) {
				typeVehiculeSelectionne = (typeVehiculeSelectionne + 1) % 4;
				modePieton = false;
			} else if (dans(15.f, 142.f, 35.f, 34.f)) {
				brancheEntree = (brancheEntree + 3) % 4;
				modePieton = false;
			} else if (dans(50.f, 142.f, 200.f, 34.f)) {
				brancheEntree = (brancheEntree + 1) % 4;
				modePieton = false;
			} else if (dans(250.f, 142.f, 35.f, 34.f)) {
				brancheEntree = (brancheEntree + 1) % 4;
				modePieton = false;
			} else if (dans(20.f, 181.f, 260.f, 34.f)) {
				modePieton = false;
			} else if (dans(72.f, 217.f, 30.f, 34.f)) {
				brancheSortie = (brancheSortie + 3) % 4;
				modePieton = false;
			} else if (dans(102.f, 217.f, 148.f, 34.f)) {
				brancheSortie = (brancheSortie + 1) % 4;
				modePieton = false;
			} else if (dans(250.f, 217.f, 35.f, 34.f)) {
				brancheSortie = (brancheSortie + 1) % 4;
				modePieton = false;
			} else if (dans(18.f, 260.f, 264.f, 38.f)) {
				modePieton = false;
				placerSelection();
			} else if (dans(20.f, 338.f, 125.f, 34.f)) {
				choixPieton = choixPieton == 0 ? 1 : choixPieton;
				modePieton = true;
			} else if (dans(155.f, 338.f, 125.f, 34.f)) {
				choixPieton = 0;
				modePieton = true;
			} else if (dans(15.f, 378.f, 35.f, 34.f)) {
				branchePieton = (branchePieton + 3) % 4;
				modePieton = true;
			} else if (dans(50.f, 378.f, 200.f, 34.f)) {
				branchePieton = (branchePieton + 1) % 4;
				modePieton = true;
			} else if (dans(250.f, 378.f, 35.f, 34.f)) {
				branchePieton = (branchePieton + 1) % 4;
				modePieton = true;
			} else if (dans(20.f, 417.f, 125.f, 34.f)) {
				choixPieton = 1;
				modePieton = true;
			} else if (dans(155.f, 417.f, 125.f, 34.f)) {
				choixPieton = 2;
				modePieton = true;
			} else if (dans(18.f, 456.f, 264.f, 38.f)) {
				modePieton = true;
				placerSelection();
			}
		});
		events.AddEventCallback<NkMouseMoveEvent>([&](NkMouseMoveEvent *event) {
			positionSourisVue = convertirPosition(event->GetX(), event->GetY());
			if (glissementDebit) {
				appliquerDebitDepuisX(positionSourisVue.x);
			}
		});
		events.AddEventCallback<NkMouseButtonReleaseEvent>(
			[&](NkMouseButtonReleaseEvent *event) {
				if (event->IsLeft())
					glissementDebit = false;
			});

		NkRenderer2D &renderer = target.GetRenderer2D();
		using HorlogeImage = std::chrono::steady_clock;
		constexpr auto intervalleImage = std::chrono::microseconds(33333);
		auto derniereImage = HorlogeImage::now();
		auto prochaineImage = derniereImage;
		renderer::NkFont font;
		NkIRenderer2D *fontRenderer = target.GetRenderer();
		const bool fontReady = fontRenderer &&
							   font.LoadEmbedded(*fontRenderer, NkEmbeddedFontId::DroidSans);

		const std::string assets = "../";
		NkTexture roundaboutTexture, carTexture, busTexture, truckTexture;
		NkTexture motorcycleTexture, pedestrianTexture;
		NkIRenderer2D *textureRenderer = target.GetRenderer();
		if (!textureRenderer ||
			!roundaboutTexture.LoadFromFile(*textureRenderer,
				(assets + "rond_point_4_branches.svg").c_str()) ||
			!carTexture.LoadFromFile(*textureRenderer, (assets + "voiture_bleue.svg").c_str()) ||
			!busTexture.LoadFromFile(*textureRenderer, (assets + "bus.svg").c_str()) ||
			!truckTexture.LoadFromFile(*textureRenderer, (assets + "camion.svg").c_str()) ||
			!motorcycleTexture.LoadFromFile(*textureRenderer, (assets + "moto.svg").c_str()) ||
			!pedestrianTexture.LoadFromFile(*textureRenderer,
				(assets + "pieton_adulte_vert_1.svg").c_str())) {
			std::cerr << "Impossible de charger une ressource SVG depuis " << assets << "\n";
			return 3;
		}

		NkSprite roundaboutSprite(roundaboutTexture);
		roundaboutSprite.SetOrigin(300.f, 300.f);
		roundaboutSprite.SetPosition({kCentreCarteX, kCentreCarteY});
		NkSprite carSprite(carTexture), busSprite(busTexture), truckSprite(truckTexture);
		NkSprite motorcycleSprite(motorcycleTexture), pedestrianSprite(pedestrianTexture);
		carSprite.SetOrigin(carTexture.GetWidth() * 0.5f, carTexture.GetHeight() * 0.5f);
		busSprite.SetOrigin(busTexture.GetWidth() * 0.5f, busTexture.GetHeight() * 0.5f);
		truckSprite.SetOrigin(truckTexture.GetWidth() * 0.5f, truckTexture.GetHeight() * 0.5f);
		motorcycleSprite.SetOrigin(motorcycleTexture.GetWidth() * 0.5f,
								   motorcycleTexture.GetHeight() * 0.5f);
		pedestrianSprite.SetOrigin(pedestrianTexture.GetWidth() * 0.5f,
								   pedestrianTexture.GetHeight() * 0.5f);
		carSprite.SetScale(0.34f, 0.34f);
		busSprite.SetScale(0.24f, 0.24f);
		truckSprite.SetScale(0.24f, 0.24f);
		motorcycleSprite.SetScale(0.6f, 0.6f);
		pedestrianSprite.SetScale(0.48f, 0.48f);

		constexpr const char *titresModules[] = {
			"Circulation normale", "Interblocages", "Solutions d'interblocage"
		};
		constexpr const char *sousTitresModules[] = {
			"Module actif",
			"Apres validation du mode normal",
			"Apres l'analyse"
		};
		constexpr float cardYs[] = {90.f, 260.f, 430.f};
		constexpr VehicleType typesVehicules[] = {
			VehicleType::Car, VehicleType::Bus,
			VehicleType::Truck, VehicleType::Motorcycle
		};
		auto dessinerBouton = [&](NkRenderWindow &boutonTarget,
								  NkRenderer2D &boutonRenderer,
								  const renderer::NkFont &boutonFont,
								  bool boutonPoliceChargee,
								  NkRect2f rectangle, const char *texte,
								  bool selectionne = false) {
			const bool survole =
				positionSourisVue.x >= rectangle.left &&
				positionSourisVue.x <= rectangle.left + rectangle.width &&
				positionSourisVue.y >= rectangle.top &&
				positionSourisVue.y <= rectangle.top + rectangle.height;
			dessinerBoutonBase(boutonTarget, boutonRenderer, boutonFont,
							   boutonPoliceChargee, rectangle, texte,
							   selectionne, survole);
		};

		while (running && window.IsOpen()) {
			while (NkEvent *event = events.PollEvent())
				(void)event;
			if (!running)
				break;

			const auto maintenant = HorlogeImage::now();
			const float deltaSecondes = std::min(
				std::chrono::duration<float>(maintenant - derniereImage).count(),
				0.1f);
			derniereImage = maintenant;
			placement.actualiserAnimation(deltaSecondes);
			placement.avancer();

			if (const auto resultat = generateur.actualiser(maintenant)) {
				statut = messagePlacement(*resultat);
			}

			target.Clear(NkColor2D{232, 224, 229, 255});
			target.Draw(static_cast<const NkDrawable &>(roundaboutSprite));
			const int ressourceSelectionnee = ressourceChoisie(
				topologie, modePieton, brancheEntree,
				Topologie::voieEntreeAutorisee(brancheEntree),
				branchePieton, choixPieton);
			dessinerRessources(renderer, topologie, brancheEntree, brancheSortie,
							   ressourceSelectionnee);
			dessinerUsagers(target, topologie, placement, carSprite, busSprite,
							truckSprite, motorcycleSprite, pedestrianSprite);

			renderer.DrawFilledRect({0.f, 0.f, 300.f, kHauteurVue},
									NkColor2D{255, 215, 224, 205});
			renderer.DrawFilledRect({0.f, 0.f, 300.f, 58.f},
									NkColor2D{250, 196, 211, 220});
			renderer.DrawRectOutline({0.f, 0.f, 300.f, kHauteurVue},
									 NkColor2D{238, 154, 177, 255}, 2.f);
			dessinerTexte(target, font, fontReady, "CIRCULATION NORMALE",
						  16.f, 18.f, 18u, NkColor2D{92, 58, 68, 255});

			dessinerTexte(target, font, fontReady, "VEHICULES", 18.f, 70.f, 15u,
						  NkColor2D{112, 67, 79, 255});
			dessinerBouton(target, renderer, font, fontReady,
						   {15.f, 103.f, 35.f, 34.f}, "<");
			dessinerBouton(target, renderer, font, fontReady,
						   {50.f, 103.f, 200.f, 34.f},
						   nomVehicule(typesVehicules[typeVehiculeSelectionne]), true);
			dessinerBouton(target, renderer, font, fontReady,
						   {250.f, 103.f, 35.f, 34.f}, ">");

			dessinerBouton(target, renderer, font, fontReady,
						   {15.f, 142.f, 35.f, 34.f}, "<");
			dessinerBouton(target, renderer, font, fontReady,
						   {50.f, 142.f, 200.f, 34.f},
						   nomBranche(brancheEntree), true);
			dessinerBouton(target, renderer, font, fontReady,
						   {250.f, 142.f, 35.f, 34.f}, ">");
			const std::string voieEntree = "Voie " +
				std::to_string(Topologie::voieEntreeAutorisee(brancheEntree) + 1) +
				" (imposee)";
			dessinerBouton(target, renderer, font, fontReady,
						   {20.f, 181.f, 260.f, 34.f},
						   voieEntree.c_str(), true);
			dessinerTexte(target, font, fontReady, "Sortie", 18.f, 218.f, 13u,
						  NkColor2D{112, 67, 79, 255});
			dessinerBouton(target, renderer, font, fontReady,
						   {72.f, 217.f, 30.f, 34.f}, "<");
			dessinerBouton(target, renderer, font, fontReady,
						   {102.f, 217.f, 148.f, 34.f},
						   nomBranche(brancheSortie), true);
			dessinerBouton(target, renderer, font, fontReady,
						   {250.f, 217.f, 35.f, 34.f}, ">");
			const int numeroItineraire = brancheEntree * Topologie::kNombreBranches +
				brancheSortie + 1;
			const std::string itineraire = "Itineraire " +
				std::to_string(numeroItineraire) + "/16";
			dessinerTexte(target, font, fontReady, itineraire.c_str(), 18.f, 244.f,
						  12u, NkColor2D{112, 67, 79, 255});
			dessinerBouton(target, renderer, font, fontReady,
						   {18.f, 260.f, 264.f, 38.f}, "PLACER VEHICULE",
						   !modePieton);

			renderer.DrawFilledRect({18.f, 310.f, 264.f, 1.f},
									NkColor2D{232, 173, 190, 255});
			dessinerTexte(target, font, fontReady, "PIETONS", 18.f, 319.f, 15u,
						  NkColor2D{112, 67, 79, 255});
			dessinerBouton(target, renderer, font, fontReady,
						   {20.f, 338.f, 125.f, 34.f}, "Trottoir", choixPieton != 0);
			dessinerBouton(target, renderer, font, fontReady,
						   {155.f, 338.f, 125.f, 34.f}, "Passage", choixPieton == 0);
			dessinerBouton(target, renderer, font, fontReady,
						   {15.f, 378.f, 35.f, 34.f}, "<");
			dessinerBouton(target, renderer, font, fontReady,
						   {50.f, 378.f, 200.f, 34.f},
						   nomBranche(branchePieton), true);
			dessinerBouton(target, renderer, font, fontReady,
						   {250.f, 378.f, 35.f, 34.f}, ">");
			if (choixPieton != 0) {
				dessinerBouton(target, renderer, font, fontReady,
							   {20.f, 417.f, 125.f, 34.f}, "Approche", choixPieton == 1);
				dessinerBouton(target, renderer, font, fontReady,
							   {155.f, 417.f, 125.f, 34.f}, "Sortie", choixPieton == 2);
			} else {
				dessinerTexte(target, font, fontReady, "Placement sur le passage cloute",
							  20.f, 425.f, 12u, NkColor2D{112, 67, 79, 255});
			}
			dessinerBouton(target, renderer, font, fontReady,
						   {18.f, 456.f, 264.f, 38.f}, "PLACER PIETON", modePieton);

			renderer.DrawFilledRect({18.f, 508.f, 264.f, 1.f},
									NkColor2D{232, 173, 190, 255});
			dessinerTexte(target, font, fontReady, "DEBIT AUTOMATIQUE", 18.f, 518.f,
						  15u, NkColor2D{112, 67, 79, 255});
			const std::string debitTexte = std::to_string(generateur.debit()) +
				" vehicules/min";
			dessinerTexte(target, font, fontReady, debitTexte.c_str(), 18.f, 536.f,
						  12u, NkColor2D{112, 67, 79, 255});
			const bool debitSurvole = positionSourisVue.x >= 18.f &&
				positionSourisVue.x <= 282.f && positionSourisVue.y >= 552.f &&
				positionSourisVue.y <= 588.f;
			renderer.DrawFilledRect({30.f, 566.f, 240.f, 6.f},
									debitSurvole ? NkColor2D{199, 116, 144, 255}
												 : NkColor2D{216, 154, 174, 255});
			const float curseurX = 30.f + 240.f *
				static_cast<float>(generateur.debit()) /
				static_cast<float>(GenerateurTrafic::kDebitMaximum);
			renderer.DrawFilledRect({30.f, 566.f, curseurX - 30.f, 6.f},
									NkColor2D{203, 91, 131, 255});
			renderer.DrawFilledCircle({curseurX, 569.f}, 9.f,
									  NkColor2D{191, 74, 116, 255});
			dessinerTexte(target, font, fontReady, "0", 25.f, 580.f, 11u,
						  NkColor2D{112, 67, 79, 255});
			dessinerTexte(target, font, fontReady, "30", 258.f, 580.f, 11u,
						  NkColor2D{112, 67, 79, 255});
			std::string ressourceTexte =
				"Ressource: " + topologie.ressource(ressourceSelectionnee).nom();
			if (ressourceTexte.size() > 36) {
				ressourceTexte.resize(33);
				ressourceTexte += "...";
			}
			dessinerTexte(target, font, fontReady, ressourceTexte.c_str(), 18.f, 598.f,
						  10u, NkColor2D{112, 67, 79, 255});
			dessinerTexte(target, font, fontReady, statut.c_str(), 18.f, 620.f, 12u,
						  NkColor2D{92, 58, 68, 255});
			dessinerTexte(target, font, fontReady,
						  "Animation ~30 i/s | vehicules et pietons",
						  18.f, 638.f, 10u, NkColor2D{112, 67, 79, 255});
			dessinerTexte(target, font, fontReady,
						  "Fleches: naviguer | Entree: placer | V/P: mode | R: sortie",
						  18.f, 657.f, 9u, NkColor2D{112, 67, 79, 255});

			renderer.DrawFilledRect({960.f, 0.f, 320.f, kHauteurVue},
									NkColor2D{255, 215, 224, 205});
			renderer.DrawFilledRect({960.f, 0.f, 320.f, 58.f},
									NkColor2D{250, 196, 211, 220});
			renderer.DrawRectOutline({960.f, 0.f, 320.f, kHauteurVue},
									 NkColor2D{238, 154, 177, 255}, 2.f);
			dessinerTexte(target, font, fontReady, "MODULES", 988.f, 18.f, 22u,
						  NkColor2D{92, 58, 68, 255});

			for (int module = 0; module < 3; ++module) {
				const bool actif = moduleActif == module;
				const bool survole = positionSourisVue.x >= 980.f &&
					positionSourisVue.x <= 1260.f &&
					positionSourisVue.y >= cardYs[module] &&
					positionSourisVue.y <= cardYs[module] + 130.f;
				const NkColor2D fond = survole
					? NkColor2D{255, 199, 215, 245}
					: actif
					? NkColor2D{245, 170, 191, 225}
					: NkColor2D{255, 226, 234, 215};
				const NkColor2D bord = survole
					? NkColor2D{199, 82, 119, 255}
					: actif
					? NkColor2D{218, 112, 145, 255}
					: NkColor2D{232, 173, 190, 255};
				renderer.DrawFilledRect({980.f, cardYs[module], 280.f, 130.f}, fond);
				renderer.DrawRectOutline({980.f, cardYs[module], 280.f, 130.f},
										 bord, (actif || survole) ? 3.f : 1.f);
				dessinerTexte(target, font, fontReady, titresModules[module],
							  1000.f, cardYs[module] + 24.f, 18u,
							  NkColor2D{92, 58, 68, 255});
				dessinerTexte(target, font, fontReady, sousTitresModules[module],
							  1000.f, cardYs[module] + 78.f, 14u,
							  actif ? NkColor2D{112, 67, 79, 255}
									: NkColor2D{133, 97, 107, 255});
			}
			dessinerTexte(target, font, fontReady, statut.c_str(), 980.f, 610.f,
						  13u, NkColor2D{112, 67, 79, 255});
			target.Display();

			prochaineImage += intervalleImage;
			const auto finImage = HorlogeImage::now();
			if (prochaineImage <= finImage)
				prochaineImage = finImage + intervalleImage;
			std::this_thread::sleep_until(prochaineImage);
		}
	}

	window.Close();
	return 0;
}
