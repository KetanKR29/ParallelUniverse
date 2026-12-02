#pragma once

#include "Track.h"
#include "PreyCar.h"
#include "HunterCar.h"
#include "CameraController.h"
#include "PlayerController.h"
#include "ObstacleManager.h"
#include "WeaponSystem.h"
#include "ParticleSystem.h"
#include "ReactionSystem.h"
#include "CarList.h"
#include "Collision.h"
#include "KeySystem.h"
#include "UniverseManager.h"
#include "IUniverse.h"
#include "Universe1.h"
#include "Universe2.h"
#include "FollowLimiter.h"
#include "ChaseHunterAI.h"
#include "AudioManager.h"
#include "UIManager.h"
#include "Renderer.h"
#include "Props.h"
#include "ScreenFX.h"
#include "SpeedLines.h"
#include "raylib.h"
#include <memory>

class Game {
public:
    Game();
    ~Game();
    void Run();

private:
    void Update();
    void Draw();
    void DrawWorld(Config::Universe target, float blend);
    void Restart();
    void HandleUniverseSwitch();
    void SaveBestScore();
    float LoadBestScore();

    // Build the non-owning context passed to universe/AI updates.
    UniverseContext BuildContext();

    Track m_track;
    PreyCar m_prey;
    HunterCar m_hunter;
    CameraController m_camera;
    PlayerController m_player;
    ObstacleManager m_obstacles;
    WeaponSystem m_weaponSystem;
    ReactionSystem m_reactionSystem;
    CarList m_carList;
    KeySystem m_keySystem;
    UniverseManager m_universeManager;

    Universe1 m_universe1;
    Universe2 m_universe2;
    std::unique_ptr<IUniverse> m_currentUniverse;

    AudioManager m_audio;
    UIManager m_ui;
    Renderer m_renderer;
    Props m_props;
    ParticleSystem m_particles;
    ScreenFX m_screenFX;
    SpeedLines m_speedLines;
    float m_bestScore;

    Config::Universe m_universe;
    Config::GameState m_state;
    bool m_quitRequested;
    int m_previousPreyLane;
    float m_score;
    float m_distanceTravelled;
    float m_lockedMessageTimer;
    float m_survivalTime;
    float m_countdownTimer;   // >0: countdown before run starts (3,2,1,GO)
    FollowLimiter m_followLimiter;
};
