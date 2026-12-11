#include "vehicle.hpp"

bool Vehicle::isEmergencyType(VehicleType type) {
    return type == VehicleType::Ambulance ||
           type == VehicleType::Pompier ||
           type == VehicleType::Cortege;
}

RoadEntitySpeedProperties Vehicle::speedPropertiesFor(VehicleType type) {
    switch (type) {
    case VehicleType::Car:
    case VehicleType::Motorcycle:
    case VehicleType::Ambulance:
    case VehicleType::Pompier:
    case VehicleType::Cortege:
        return RoadEntitySpeedProperties{3, 1, 3};
    case VehicleType::Bus:
    case VehicleType::Truck:
        return RoadEntitySpeedProperties{2, 1, 2};
    }
    return RoadEntitySpeedProperties{3, 1, 3};
}

Vehicle::Vehicle(VehicleType type, int initialNice)
    : RoadEntity(ProcessKind::Vehicle,
                 ProcessPhase::Roule,
                 speedPropertiesFor(type),
                 isEmergencyType(type) ? kEmergencyBasePriority : kDefaultBasePriority,
                 initialNice),
      typeV_(type),
      inRing_(false) {}

bool Vehicle::isEmergency() const {
    return isEmergencyType(typeV_);
}
