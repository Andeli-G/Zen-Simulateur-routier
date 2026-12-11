#include "RoadEntity.hpp"

#include <algorithm>

std::atomic<int> RoadEntity::nextId_{1};

int RoadEntity::clampNice(int value) {
    return std::max(kMinNice, std::min(kMaxNice, value));
}

RoadEntity::RoadEntity(ProcessKind kind,
                       ProcessPhase initialPhase,
                       const RoadEntitySpeedProperties& speedProperties,
                       int basePriority,
                       int initialNice)
    : id_(nextId_.fetch_add(1)),
      kind_(kind),
      phase_(initialPhase),
      speedProperties_(speedProperties),
      speed_(0),
      acquiredCount_(0),
      releasedCount_(0),
      basePriority_(basePriority),
      nice_(clampNice(initialNice)),
      waitingTicks_(0),
      exited_(false) {}

void RoadEntity::setSpeed(int speed) {
    speed_ = std::max(0, std::min(speedProperties_.maxSpeed, speed));
}

bool RoadEntity::recordRelease() {
    if (releasedCount_ >= acquiredCount_) {
        return false;
    }
    ++releasedCount_;
    return true;
}

void RoadEntity::setNice(int nice) {
    nice_ = clampNice(nice);
}

void RoadEntity::adjustNice(int delta) {
    nice_ = clampNice(nice_ + delta);
}

