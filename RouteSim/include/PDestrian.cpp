#include "PDestrian.hpp"

RoadEntitySpeedProperties PDestrian::speedPropertiesFor(HumanAges age) {
    switch (age) {
    case HumanAges::Young:
        return RoadEntitySpeedProperties{3, 2, 3};
    case HumanAges::Adult:
    case HumanAges::Old:
        return RoadEntitySpeedProperties{2, 1, 2};
    }
    return RoadEntitySpeedProperties{2, 2, 2};
}

PDestrian::PDestrian(const std::string& name, HumanAges age, int initialNice)
    : RoadEntity(ProcessKind::Pedestrian,
                 ProcessPhase::Roule,
                 speedPropertiesFor(age),
                 kPedestrianBasePriority,
                 initialNice),
      name_(name),
      age_(age) {}

