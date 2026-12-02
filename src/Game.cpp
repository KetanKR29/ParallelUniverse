#include "Game.h"

#include <string>
#include <sstream>
#include <memory>
#include <cmath>
#include <fstream>

#include "rlgl.h"

Game::Game()
    : m_prey(),
      m_hunter(),
      m_universe(Config::Universe::ONE),
      m_state(Config::GameState::MAIN_MENU),
      m_quitRequested(false),
      m_previousPreyLane(1),
      m_score(0.0f),
      m_distanceTravelled(0.0f),
      m_lockedMessageTimer(0.0f),
      m_survivalTime(0.0f),
      m_currentUniverse(std::make_unique<Universe1>()),
      m_particles(Config::PARTICLE_MAX),
      m_screenFX(),
      m_bestScore(0.0f),
      m_countdownTimer(0.0f) {
    InitWindow(Config::WINDOW_WIDTH, Config::WINDOW_HEIGHT, Config::WINDOW_TITLE);
    SetTargetFPS(Config::TARGET_FPS);

    // Hunter uses hunter-specific movement params
    m_hunter.SetMovementParams(Config::HUNTER_MAX_SPEED, Config::HUNTER_ACCEL,
                               Config::HUNTER_LANE_SPEED);
    // U1 hunter uses chase AI
    m_hunter.SetAI(std::make_unique<ChaseHunterAI>());

    // Initialise audio (silent if device unavailable)
    m_audio.Init();

    // Initialise the renderer (needs the OpenGL context created by InitWindow).
    m_renderer.Init(Config::WINDOW_WIDTH, Config::WINDOW_HEIGHT);

    // Initialise props (visual-only roadside scenery).
    m_props.Init(Config::WINDOW_WIDTH, Config::WINDOW_HEIGHT);

    // Initialise screen effects (needs OpenGL context).
    m_screenFX.Init();
    m_speedLines.Init();

    // Do NOT Restart() here — the game opens on the animated main menu.
    // Restart() is called when the player clicks PLAY.

    // Load persisted best score from disk
    m_bestScore = LoadBestScore();
}

Game::~Game() {
    m_props.Shutdown();
    m_renderer.Shutdown();
    m_audio.Shutdown();
    CloseWindow();
}

UniverseContext Game::BuildContext() {
    UniverseContext ctx;
    ctx.prey = &m_prey;
    ctx.hunter = &m_hunter;
    ctx.carList = &m_carList;
    ctx.player = &m_player;
    ctx.obstacles = &m_obstacles;
    ctx.weaponSystem = &m_weaponSystem;
    ctx.reactionSystem = &m_reactionSystem;
    ctx.keySystem = &m_keySystem;
    ctx.universeManager = &m_universeManager;
    ctx.camera = &m_camera;
    ctx.track = &m_track;
    ctx.audio = &m_audio;
    ctx.state = &m_state;
    ctx.score = &m_score;
    ctx.distanceTravelled = &m_distanceTravelled;
    ctx.lockedMessageTimer = &m_lockedMessageTimer;
    ctx.quitRequested = &m_quitRequested;
    return ctx;
}

void Game::Restart() {
    TraceLog(LOG_INFO, "Game: Restart() entered");
    m_state = Config::GameState::PLAYING;
    m_score = 0.0f;
    m_distanceTravelled = 0.0f;
    m_previousPreyLane = 1;
    m_lockedMessageTimer = 0.0f;
    m_survivalTime = 0.0f;
    m_quitRequested = false;
    m_universe = Config::Universe::ONE;

    m_prey.ResetHP();
    m_hunter.ResetHP();

    // Rebuild the car list: HEAD -> Hunter -> Prey -> NULL (U2 logical order)
    m_carList.Clear();
    m_carList.PushBack(&m_hunter);
    m_carList.PushBack(&m_prey);

    // Reset track so the road is visible again after a universe switch / restart
    m_track.Reset();

    m_keySystem.Reset();
    m_universeManager.Reset();
    m_obstacles = ObstacleManager();
    m_weaponSystem.Reset();
    m_reactionSystem = ReactionSystem();

    // Start in Universe 1
    m_currentUniverse = std::make_unique<Universe1>();
    {
        UniverseContext ctx = BuildContext();
        m_currentUniverse->Enter(ctx);
    }
    m_hunter.SetAI(std::make_unique<ChaseHunterAI>());

    // Start music for the current universe
    m_audio.StartMusic(m_universe);
    m_audio.PlayEngineLoop();

    // Countdown before gameplay begins (3, 2, 1, GO)
    m_countdownTimer = Config::COUNTDOWN_DURATION;
}

void Game::Update() {
    // ---- Mute toggle ----
    if (IsKeyPressed(KEY_M)) {
        m_audio.SetMuted(!m_audio.IsMuted());
        m_audio.PlayMenuClick();
    }

    // ---- State machine ----
    if (m_state == Config::GameState::MAIN_MENU) {
        m_ui.SetScreen(UIScreen::MAIN_MENU);
        // Animated menu background (3D road scrolling, palette cross-fade).
        // Runs before drawing so the menu has a moving backdrop.
        m_ui.DrawMenuBackground(GetFrameTime(), m_prey.GetPosition());

        UIMenuAction action = m_ui.UpdateMenuInput(GetFrameTime());
        if (action == UIMenuAction::Play) {
            TraceLog(LOG_INFO, "UI: Play action received by Game, state -> PLAYING");
            m_state = Config::GameState::PLAYING;
            m_ui.SetBestScore(m_bestScore);  // ensure best is current
            TraceLog(LOG_INFO, "Game: calling Restart()");
            Restart();
            TraceLog(LOG_INFO, "Game: Restart() complete");
        } else if (action == UIMenuAction::Controls) {
            m_state = Config::GameState::HOW_TO_PLAY;
        } else if (action == UIMenuAction::Quit) {
            m_quitRequested = true;
        }
        m_audio.Update(GetFrameTime(), m_prey.GetSpeed());
        return;
    }

    if (m_state == Config::GameState::HOW_TO_PLAY) {
        // Controls screen drawn as overlay on top of the menu background.
        m_ui.DrawMenuBackground(GetFrameTime(), m_prey.GetPosition());
        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE) ||
            IsMouseButtonPressed(MOUSE_LEFT_BUTTON) || IsKeyPressed(KEY_ESCAPE)) {
            m_state = Config::GameState::MAIN_MENU;
            m_audio.PlayMenuClick();
        }
        m_audio.Update(GetFrameTime(), m_prey.GetSpeed());
        return;
    }

    if (m_state == Config::GameState::PAUSED) {
        m_ui.SetScreen(UIScreen::PAUSED);
        UIMenuAction action = m_ui.UpdateMenuInput(GetFrameTime());
        if (action == UIMenuAction::Resume) {
            m_state = Config::GameState::PLAYING;
        } else if (action == UIMenuAction::Restart) {
            Restart();
        } else if (action == UIMenuAction::MainMenu) {
            m_state = Config::GameState::MAIN_MENU;
        }
        m_audio.Update(GetFrameTime(), m_prey.GetSpeed());
        return;
    }

    if (m_state == Config::GameState::GAME_OVER) {
        m_ui.SetScreen(UIScreen::GAME_OVER);
        UIMenuAction action = m_ui.UpdateMenuInput(GetFrameTime());
        if (action == UIMenuAction::Restart) {
            if (m_score > m_bestScore) m_bestScore = m_score;
            m_ui.SetBestScore(m_bestScore);
            SaveBestScore();
            Restart();
        } else if (action == UIMenuAction::MainMenu) {
            if (m_score > m_bestScore) m_bestScore = m_score;
            m_ui.SetBestScore(m_bestScore);
            SaveBestScore();
            m_state = Config::GameState::MAIN_MENU;
        }
        m_audio.Update(GetFrameTime(), m_prey.GetSpeed());
        return;
    }

    // ---- PLAYING ----
    if (IsKeyPressed(KEY_ESCAPE)) {
        m_quitRequested = true;
        return;
    }
    if (IsKeyPressed(KEY_P)) {
        m_state = Config::GameState::PAUSED;
        m_audio.StopEngineLoop();
        return;
    }

    float deltaTime = GetFrameTime();

    // F2 cycles visual quality: LOW / MEDIUM / HIGH
    if (IsKeyPressed(KEY_F2)) {
        int next = m_screenFX.GetQuality() + 1;
        if (next > 2) next = 0;
        m_screenFX.SetQuality(next);
    }

    // ---- Universe switch requests (only when not transitioning) ----
    // Switching is now portal-driven only: drive through an active portal.
    // The SPACE key no longer switches universes.
    if (!m_universeManager.IsTransitioning()) {
        if (m_keySystem.IsPortalActive() &&
            m_keySystem.TryTriggerPortal(m_prey.GetPosition(),
                                         m_distanceTravelled)) {
            Config::Universe target =
                (m_universe == Config::Universe::ONE)
                    ? Config::Universe::TWO
                    : Config::Universe::ONE;
            m_universeManager.RequestSwitch(m_universe, target);
            m_audio.PlaySwitchWhoosh();
        }
        if (Config::DEBUG_FREE_SWITCH) {
            if (IsKeyPressed(KEY_ONE) &&
                m_universe != Config::Universe::ONE) {
                m_universeManager.RequestSwitch(m_universe,
                                                Config::Universe::ONE);
                m_audio.PlaySwitchWhoosh();
            }
            if (IsKeyPressed(KEY_TWO) &&
                m_universe != Config::Universe::TWO) {
                m_universeManager.RequestSwitch(m_universe,
                                                Config::Universe::TWO);
                m_audio.PlaySwitchWhoosh();
            }
        }
    }

    // ---- Handle completed transition ----
    if (m_universeManager.Update(deltaTime)) {
        HandleUniverseSwitch();
        m_universe = m_universeManager.GetCurrentUniverse();
        m_audio.StartMusic(m_universe);
    }

    // ---- Transition: freeze gameplay (camera still updates) ----
    if (m_universeManager.IsTransitioning()) {
        m_camera.SetFovOffset(m_screenFX.GetFovPulse());
        m_camera.Update(m_prey.GetPosition(), deltaTime, m_prey.GetSpeed());
        if (m_lockedMessageTimer > 0.0f) m_lockedMessageTimer -= deltaTime;
        m_audio.Update(deltaTime, m_prey.GetSpeed());
        return;
    }

    // ---- Normal gameplay ----
    // Countdown before run starts (3, 2, 1, GO): gameplay frozen, but
    // camera/audio still update so the scene stays alive.
    if (m_countdownTimer > 0.0f) {
        m_countdownTimer -= deltaTime;
        if (m_countdownTimer < 0.0f) m_countdownTimer = 0.0f;
        m_camera.SetFovOffset(m_screenFX.GetFovPulse());
        m_camera.Update(m_prey.GetPosition(), deltaTime, m_prey.GetSpeed());
        m_audio.SetEngineSpeed(m_prey.GetSpeed() / Config::MAX_SPEED);
        m_audio.PlayEngineLoop();
        m_audio.Update(deltaTime, m_prey.GetSpeed());
        return;
    }

    // Countdowns
    if (m_lockedMessageTimer > 0.0f) m_lockedMessageTimer -= deltaTime;

    // Delegate all gameplay to the current universe object.
    // This removes all universe if/else branches from Game.
    m_camera.SetFovOffset(m_screenFX.GetFovPulse());
    UniverseContext ctx = BuildContext();
    m_currentUniverse->Update(deltaTime, ctx);

    // Keep roadside props in sync with recycled track segments.
    m_props.UpdateSegments(m_track.GetSegments(), m_universe);
    m_particles.Update(deltaTime);
    m_screenFX.Update(deltaTime, m_prey.GetHP(),
                      (int)m_universe, m_prey.GetSpeed());

    // Apply follow limiter in Universe 2: prey cannot overtake hunter.
    // Uses FollowLimiter class (not direct position hacking in Game).
    if (m_universe == Config::Universe::TWO) {
        float preyZ = m_prey.GetPosition().z;
        float preySpeed = m_prey.GetSpeed();
        bool blocked = m_followLimiter.Apply(preyZ, preySpeed,
            m_hunter.GetPosition().z, m_hunter.GetSpeed(), deltaTime);
        m_prey.SetPosition(m_prey.GetPosition().x, m_prey.GetPosition().y, preyZ);
        m_prey.SetSpeed(preySpeed);
    }

    // Track survival time in Universe 2
    if (m_universe == Config::Universe::TWO) {
        m_survivalTime += deltaTime;
    }

    // Engine audio pitch follows speed (handled here since it's cross-universe)
    float speedNorm = m_prey.GetSpeed() / Config::MAX_SPEED;
    if (speedNorm > 1.0f) speedNorm = 1.0f;
    m_audio.SetEngineSpeed(speedNorm);
    m_audio.PlayEngineLoop();

    // Brake squeal when braking
    if (m_player.IsBraking()) {
        m_audio.PlayBrakeSqueal();
    }

    // Exhaust puffs when accelerating (visual only)
    static float exhaustTimer = 0.0f;
    if (m_player.IsAccelerating() && m_prey.GetSpeed() > 5.0f) {
        exhaustTimer += deltaTime;
        float exhaustInterval = 0.15f + (1.0f - m_prey.GetSpeed() /
                                         Config::MAX_SPEED) * 0.15f;
        if (exhaustTimer >= exhaustInterval) {
            Vector3 puffPos = m_prey.GetPosition();
            puffPos.z += Config::CAR_LENGTH * 0.5f;  // behind the car
            m_particles.EmitExhaust(puffPos);
            exhaustTimer = 0.0f;
        }
    } else {
        exhaustTimer = 0.0f;
    }

    m_audio.Update(deltaTime, m_prey.GetSpeed());

    // Speed lines: faster = more visible
    m_speedLines.Update(m_prey.GetSpeed(), deltaTime);

    m_score = m_distanceTravelled;
}

void Game::HandleUniverseSwitch() {
    Config::Universe from =
        (m_universe == Config::Universe::ONE) ? Config::Universe::TWO
                                              : Config::Universe::ONE;
    Config::Universe to = m_universeManager.GetTargetUniverse();

    // Exit current universe
    UniverseContext ctx = BuildContext();
    m_currentUniverse->Exit(ctx);

    if (from == Config::Universe::ONE && to == Config::Universe::TWO) {
        // U1 -> U2: hunter goes ahead of prey in the SAME lane.
        // Placing the hunter directly in front (same lane, ahead by
        // U2_HUNTER_LEAD) puts its line of fire in the prey's path,
        // making incoming bullets harder to avoid.
        // Rebuild car list: HEAD -> Hunter -> Prey -> NULL (U2 logic)
        m_carList.Clear();
        m_carList.PushBack(&m_hunter);
        m_carList.PushBack(&m_prey);

        // Place hunter directly in front of prey (same lane, ahead by U2_HUNTER_LEAD)
        int hunterLane = m_prey.GetCurrentLane();
        float hunterZ = m_prey.GetPosition().z - Config::U2_HUNTER_LEAD;

        m_hunter.SetPosition(Config::LANE_CENTER_X[hunterLane],
                             Config::CAR_HEIGHT * 0.5f, hunterZ);
        m_hunter.SetMovementParams(Config::U2_HUNTER_SPEED,
                                   Config::U2_HUNTER_ACCEL,
                                   Config::U2_LANE_SPEED);
        m_hunter.SetSpeed(m_prey.GetSpeed());
        m_hunter.ResetHP();
        m_hunter.SetTargetLane(hunterLane);
        m_hunter.SetAI(std::make_unique<ReactiveHunterAI>());

        // Clear obstacles, reaction queue, and weapon for a clean U2 start
        m_obstacles = ObstacleManager();
        m_reactionSystem = ReactionSystem();
        m_weaponSystem.Reset();

        // Prey gets full HP and invulnerability on entering U2 so the switch
        // cannot cause an unfair instant hit.
        m_prey.ResetHP();
        m_prey.Hit();
    } else if (from == Config::Universe::TWO && to == Config::Universe::ONE) {
        // U2 -> U1: hunter goes behind prey
        // Clear projectiles
        m_weaponSystem.Reset();

        // Place hunter behind prey
        float hunterZ = m_prey.GetPosition().z + Config::HUNTER_START_GAP;
        m_hunter.SetPosition(Config::LANE_CENTER_X[1],
                             Config::CAR_HEIGHT * 0.5f, hunterZ);
        m_hunter.SetMovementParams(Config::HUNTER_MAX_SPEED,
                                   Config::HUNTER_ACCEL,
                                   Config::HUNTER_LANE_SPEED);
        m_hunter.SetTargetLane(1);
        m_hunter.SetAI(std::make_unique<ChaseHunterAI>());

        // Reset hunter lane cooldown
        static_cast<ChaseHunterAI*>(m_hunter.GetAI())->ResetCooldown();
    }

    // Enter new universe — swap m_currentUniverse first so the correct
    // Enter() runs (Universe1::Enter for U1, Universe2::Enter for U2).
    // Rebuild ctx AFTER all reassignments so ctx.obstacles/ctx.weaponSystem
    // etc. are not dangling pointers (avoids 0xC0000005 access violation).
    if (to == Config::Universe::ONE) {
        m_currentUniverse = std::make_unique<Universe1>();
    } else {
        m_currentUniverse = std::make_unique<Universe2>();
    }
    m_universe = to;
    ctx = BuildContext();  // rebuild after reassignments
    m_currentUniverse->Enter(ctx);
}

void Game::DrawWorld(Config::Universe target, float blend) {
    m_renderer.BeginScene(m_camera.GetCamera(), m_universe, target, blend);

    // Road/ground/barriers drawn with default pipeline (no shader, no fog).
    m_track.DrawGround(m_prey.GetPosition().z, m_universe);
    m_track.DrawRoad(m_prey.GetPosition().z, m_universe);
    m_track.DrawBarriers(m_prey.GetPosition().z, m_universe);

    m_props.Draw(m_universe, m_prey.GetPosition().z, blend);
    m_obstacles.Draw(m_universe);
    m_weaponSystem.Draw(m_universe);
    m_keySystem.Draw(m_universe);
    m_prey.Draw(m_universe);
    m_hunter.Draw(m_universe);

    // Universe-specific 3D (weapon for U2, nothing for U1)
    m_currentUniverse->Draw3D(m_universe);

    // Particles (trails, impacts, key sparkles)
    m_particles.Draw();

    m_renderer.EndScene3D();
}

void Game::Draw() {
    BeginDrawing();
    ClearBackground(Config::SkyColour(m_universe));

    Config::Universe target = m_universe;
    float blend = 0.0f;
    if (m_universeManager.IsTransitioning()) {
        target = m_universeManager.GetTargetUniverse();
        blend = m_universeManager.GetTransitionProgress();
    }

    // Sky background (2D, depth writes off so it never occludes the 3D scene).
    m_renderer.SetCameraZ(m_prey.GetPosition().z);
    m_renderer.DrawSky(m_universe, target, blend);

    if (m_state == Config::GameState::MAIN_MENU) {
        m_ui.DrawMainMenu();
        EndDrawing();
        return;
    }

    if (m_state == Config::GameState::HOW_TO_PLAY) {
        m_ui.DrawControls();
        EndDrawing();
        return;
    }

    if (m_state == Config::GameState::PAUSED) {
        DrawWorld(m_universe, 0.0f);
        m_ui.DrawPause();
        EndDrawing();
        return;
    }

    if (m_state == Config::GameState::GAME_OVER) {
        DrawWorld(m_universe, 0.0f);
        m_ui.DrawGameOver(m_score, m_distanceTravelled, m_universe);
        EndDrawing();
        return;
    }

    // ---- PLAYING ----
    DrawWorld(target, blend);

    // 2D screen effects (hit flash, switch flash, vignette) before HUD.
    m_screenFX.Draw2D();

    // Speed lines (over 3D scene, below HUD)
    m_speedLines.Draw();

    // Countdown overlay during the run-start countdown (3, 2, 1, GO)
    if (m_countdownTimer > 0.0f) {
        int number = static_cast<int>(std::ceilf(m_countdownTimer));
        if (number > 3) number = 3;
        const char* text = (number <= 0) ? "GO!" : std::to_string(number).c_str();
        int fontSize = 120;
        int textW = MeasureText(text, fontSize);
        Color countdownColour = (number <= 0) ? Color{0, 255, 100, 255}
                                              : Color{255, 255, 255, 255};
        DrawText(text, Config::WINDOW_WIDTH / 2 - textW / 2,
                 Config::WINDOW_HEIGHT / 2 - fontSize / 2, fontSize,
                 countdownColour);
    }

    // Transition overlay (drawn on top of 3D, below HUD)
    m_universeManager.DrawTransition();

    // HUD (moved to UIManager)
    m_ui.DrawHud(m_universe, m_prey, m_hunter, m_keySystem, m_universeManager,
                 m_weaponSystem, m_followLimiter,
                 m_score, m_distanceTravelled, m_survivalTime,
                 m_lockedMessageTimer,
                 m_state == Config::GameState::GAME_OVER);

    EndDrawing();
}

void Game::Run() {
    while (!WindowShouldClose() && !m_quitRequested) {
        Update();
        Draw();
    }
    CloseWindow();
}

// ---- Best score persistence (simple text file next to the executable) ----

// Returns the path to the best-score file (next to the executable).
static std::string BestScorePath() {
    return "best_score.txt";
}

float Game::LoadBestScore() {
    std::ifstream file(BestScorePath());
    if (!file.is_open()) return 0.0f;
    float value = 0.0f;
    file >> value;
    return value;
}

void Game::SaveBestScore() {
    std::ofstream file(BestScorePath(), std::ios::trunc);
    if (!file.is_open()) return;
    file << static_cast<int>(m_bestScore);
}
