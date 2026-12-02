#pragma once

#include "Config.h"

// Context passed to hunter AI decisions. Holds pointers to systems the AI
// needs (non-owning).
struct HunterAIContext {
    class Car* prey = nullptr;
    class CarList* carList = nullptr;
    class ReactionSystem* reactionSystem = nullptr;
    class ObstacleManager* obstacles = nullptr;
    class WeaponSystem* weaponSystem = nullptr;
    float* distanceTravelled = nullptr;  // for difficulty ramp (U2)
};

// Pure virtual hunter AI strategy interface.
// Behaviour: Abstraction (pure virtual interface), Strategy pattern
// (algorithm swapped at runtime via unique_ptr).
class IHunterAI {
public:
    virtual ~IHunterAI() = default;

    // Decide hunter's target lane, acceleration, braking, and weapon intent.
    // Called once per frame. O(1) typically.
    virtual void Update(class HunterCar& hunter, const HunterAIContext& ctx,
                        float dt) = 0;

    // Reset lane-change cooldown. O(1).
    virtual void ResetCooldown() = 0;
};
