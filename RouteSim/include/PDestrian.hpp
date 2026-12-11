#pragma once

#include "RoadEntity.hpp"
#include <string>
/*Un humain est determine par son age, son nom et son sexe, ces elements peuvent modifier sa vitesse de deplacement*/
enum class HumanAges {
    Young,
    Adult,
    Old
};

/*Par souci de collision, faisons en sorte qu'un pieton ait une plus petite priorite de base qu'une voiture*/

class PDestrian : public RoadEntity {
public:
    static constexpr int kPedestrianBasePriority = 5;  ///< b_H provisoire

private:
    std::string name_;
    HumanAges age_;

public:
    PDestrian(const std::string& name, HumanAges age, int initialNice = 0);

    const std::string& getName() const { return name_; }
    HumanAges getAge() const { return age_; }

    static RoadEntitySpeedProperties speedPropertiesFor(HumanAges age);
};


using Pedestrian = PDestrian;

