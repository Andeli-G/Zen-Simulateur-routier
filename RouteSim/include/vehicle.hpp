#pragma once

#include "RoadEntity.hpp"

// Les types Ambulance, Pompier et Cortege sont prioritaires (urgence, b_u < b_0).
enum class VehicleType {
    Car,
    Bus,
    Truck,
    Motorcycle,
    Ambulance,
    Pompier,
    Cortege
};
/*La classe vehicule herite de roadentities en donnant une priorite de base plus faible aux vehicules d'urgence*/
class Vehicle : public RoadEntity {
public:
    static constexpr int kDefaultBasePriority = 10;    ///< b_0 provisoire
    static constexpr int kEmergencyBasePriority = 0;   ///< b_u provisoire (b_u < b_0)

private:
    VehicleType typeV_;
    bool inRing_;

public:
    explicit Vehicle(VehicleType type, int initialNice = 0);

    VehicleType getType() const { return typeV_; }
    bool isEmergency() const;

    bool isInRing() const { return inRing_; }
    void setInRing(bool inRing) {
        inRing_ = inRing;
        setNice(inRing ? -1 : 0);
    }

    static bool isEmergencyType(VehicleType type);
    static RoadEntitySpeedProperties speedPropertiesFor(VehicleType type);
};

