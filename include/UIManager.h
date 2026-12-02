#pragma once

#include <string>

#include "Config.h"
#include "Car.h"
#include "ds/Stack.h"
#include "KeySystem.h"
#include "UniverseManager.h"
#include "WeaponSystem.h"
#include "FollowLimiter.h"
#include "raylib.h"

// Result of menu input processing.
// Gameplay classes must NOT depend on this; only Game.cpp interprets it.
enum class UIMenuAction {
    None,
    Play,          // start a new run
    Controls,      // open controls screen
    Quit,          // close the game
    Back,          // return to previous screen
    Resume,        // resume paused game
    Restart,       // restart current run
    MainMenu,      // return to main menu
};

// Menu screen IDs for the navigation stack.
// Behaviour: Stack<T> (LIFO) used for menu/pause screen navigation.
enum class UIScreen { MAIN_MENU, CONTROLS, PAUSED, GAME_OVER };

// Draws all UI: animated main menu, controls, pause, game over, HUD,
// key-collect banner, locked-message banner.
// UIManager holds only transient UI state; all gameplay data is passed in
// each frame. Gameplay classes do not depend on UIManager.
// Behaviour: Encapsulation (UI logic isolated).
class UIManager {
public:
    UIManager();
    ~UIManager();

    // Process menu input once per frame. Returns the action Game should take.
    // Only meaningful while a menu overlay is active (not PLAYING).
    UIMenuAction UpdateMenuInput(float dt);

    // ---- Animated main-menu background (3D road scrolling + palette fade) ----
    // Call from Game while in MAIN_MENU state, before drawing the menu overlay.
    // Requires BeginMode3D/EndMode3D to be active (called from DrawWorld-like
    // scope). Pass current prey position so the road scrolls with it.
    void DrawMenuBackground(float dt, const Vector3& cameraPos);

    // ---- Drawing overlays (2D, after EndMode3D, before HUD) ----

    // Main menu overlay (full screen). Returns true if PLAY was chosen.
    void DrawMainMenu();

    // Controls screen overlay.
    void DrawControls();

    // Pause screen overlay.
    void DrawPause();

    // Game over overlay. Shows score, distance, session best, ending universe.
    void DrawGameOver(float score, float distance, Config::Universe universe);

    // HUD overlay drawn over the 3D scene while playing.
    void DrawHud(Config::Universe universe, Car& prey, Car& hunter,
                 KeySystem& keySystem, UniverseManager& universeManager,
                 WeaponSystem& weaponSystem, FollowLimiter& followLimiter,
                 float score, float distanceTravelled, float survivalTime,
                 float lockedMessageTimer, bool gameOver);

    // Session best score (persists for the lifetime of the Game object).
    float GetBestScore() const { return m_bestScore; }
    void SetBestScore(float s) { m_bestScore = s; }

    // Sync the UI overlay screen with the game state so input handling
    // (MAIN_MENU / PAUSED / GAME_OVER) matches the screen being drawn.
    void SetScreen(UIScreen screen) { m_screen = screen; }

private:
    // Current overlay screen (only one shown at a time).
    UIScreen m_screen;

    // Menu selection index (context-dependent meaning).
    int m_menuSelected;

    // Pending action returned after fade-out completes.
    UIMenuAction m_pendingAction;

    // Fade transition alpha (0..1) between states.
    float m_fadeAlpha;
    float m_fadeDir;  // +1 fading in, -1 fading out

    // Animated background state.
    float m_bgTime;           // seconds, for palette cross-fade + drift
    float m_titlePulse;       // seconds, for title pulsing glow

    // Button hover animation per button.
    float m_buttonHoverAlpha[4];

    // Session best score.
    float m_bestScore;

    Stack<UIScreen> m_screenStack;  // not heavily used now; kept for back nav

    // ---- Shared visual helpers ----
    // Rounded semi-transparent panel.
    void DrawPanel(float x, float y, float w, float h) const;
    // Title with drop shadow + pulsing glow.
    void DrawTitleShadow(const char* text, float x, float y,
                         float fontSize) const;
    // Button with hover/selected highlight. Returns true if hovered.
    bool DrawButton(const char* label, float x, float y, float w, float h,
                    int index);
    bool ButtonHovered(float x, float y, float w, float h) const;

    // Draw a line of key-binding text.
    void DrawKeyHint(const char* keys, const char* desc, float x, float y,
                     float fontSize) const;
};
