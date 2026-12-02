#pragma once

#include "Config.h"

// Forward declarations
class Car;
class HunterCar;
class CarList;
class PlayerController;
class ObstacleManager;
class WeaponSystem;
class ReactionSystem;
class KeySystem;
class UniverseManager;
class CameraController;
class Track;
class AudioManager;

// Context passed to each universe. Non-owning pointers to systems.
// Behaviour: Encapsulation (groups related dependencies), Dependency
// Inversion (universe depends on context abstraction, not concrete Game).
struct UniverseContext {
    class Car* prey = nullptr;
    class HunterCar* hunter = nullptr;
    CarList* carList = nullptr;
    PlayerController* player = nullptr;
    ObstacleManager* obstacles = nullptr;
    WeaponSystem* weaponSystem = nullptr;
    ReactionSystem* reactionSystem = nullptr;
    KeySystem* keySystem = nullptr;
    UniverseManager* universeManager = nullptr;
    CameraController* camera = nullptr;
    Track* track = nullptr;
    AudioManager* audio = nullptr;

    // Game state / score (owned by Game)
    Config::GameState* state = nullptr;
    float* score = nullptr;
    float* distanceTravelled = nullptr;
    float* lockedMessageTimer = nullptr;
    bool* quitRequested = nullptr;
};

// Pure virtual universe interface. Each universe encapsulates its own
// update/draw behaviour, removing universe if/else branches from Game.
// Behaviour: Abstraction (pure virtual interface), Polymorphism (Universe1/
// Universe2 implement it), Strategy pattern (swapped via unique_ptr).
class IUniverse {
public:
    virtual ~IUniverse() = default;

    // Called when entering this universe (with context to reposition AI,
    // swap strategies, etc.). O(1).
    virtual void Enter(UniverseContext& ctx) = 0;

    // Per-frame update. O(n) where n = obstacles/projectiles.
    virtual void Update(float dt, UniverseContext& ctx) = 0;

    // Called when exiting this universe. O(1).
    virtual void Exit(UniverseContext& ctx) = 0;

    // Draw 3D entities specific to this universe (beyond common entities).
    // O(1) typically.
    virtual void Draw3D(Config::Universe u) const = 0;

    virtual Config::Universe GetUniverse() const = 0;
};
