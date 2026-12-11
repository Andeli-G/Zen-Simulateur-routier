#pragma once

#include <atomic>

enum class ProcessKind {
    Vehicle,    
    Pedestrian  
};

enum class ProcessPhase {
    Roule, 
    Attend 
};
struct RoadEntitySpeedProperties {
    int maxSpeed;    
    int maxAcceleration;  
    int maxDeceleration;  
};

class RoadEntity {
public:
    static constexpr int kMinNice = -20;
    static constexpr int kMaxNice = 19;

private:
    static std::atomic<int> nextId_;

    int id_;
    ProcessKind kind_;
    ProcessPhase phase_;
    RoadEntitySpeedProperties speedProperties_;
    int speed_;
    int acquiredCount_;   // r_a : nombre de ressources acquises
    int releasedCount_;   // r_l: nombre de ressources libérées
    int basePriority_;    // b_p : priorité de base
    int nice_;            // nice_p ∈ [-20, 19]
    int waitingTicks_;    // Compteur d'attente
    bool exited_;         // Vrai après la transition Sortie

    static int clampNice(int value);

public:
    RoadEntity(ProcessKind kind,
               ProcessPhase initialPhase,
               const RoadEntitySpeedProperties& speedProperties,
               int basePriority,
               int initialNice = 0);
    virtual ~RoadEntity() = default;
//Une fonction vistuelle est une fonction qui est utilisee pour le polymorphisme, elle permet de redefinir comment les processus agissent en fonction de leurs classes 

    int getId() const { return id_; }
    ProcessKind getKind() const { return kind_; }

    ProcessPhase getPhase() const { return phase_; }
    void setPhase(ProcessPhase phase) { phase_ = phase; }

    const RoadEntitySpeedProperties& getSpeedProperties() const { return speedProperties_; }
    int getSpeed() const { return speed_; }
    void setSpeed(int speed);

  //Un processus acquiert et libere les ressources de maniere progressive
    int getAcquiredCount() const { return acquiredCount_; }
    int getReleasedCount() const { return releasedCount_; }
    int heldCount() const { return acquiredCount_ - releasedCount_; }
    bool canAcquireWithOverlap(int maxOverlap = 2) const {
        return heldCount() < maxOverlap;
    }
    void recordAcquire() { ++acquiredCount_; }
    bool recordRelease();

    // Priorité effective π_p = b_p + nice_p (plus petit = plus prioritaire)
    int getBasePriority() const { return basePriority_; }
    void setBasePriority(int basePriority) { basePriority_ = basePriority; }
    int getNice() const { return nice_; }
    void setNice(int nice);
    void adjustNice(int delta);
    int effectivePriority() const { return basePriority_ + nice_; }

    // Suivi anti-famine (vieillissement) et sortie 
    int getWaitingTicks() const { return waitingTicks_; }
    void incrementWaitingTicks() { ++waitingTicks_; }
    void resetWaitingTicks() { waitingTicks_ = 0; }

    bool hasExited() const { return exited_; }
    void markExited() { exited_ = true; }
};


