#pragma once

#include "raylib.h"

// ---------------------------------------------------------------------------
// ScreenFX: cheap glow and screen effects (no shaders).
// Rendering layer only — gameplay classes must NOT include it.
// The game loop calls ScreenFX::Update(...) once per frame with gameplay
// state (hp, universeId, speed), then Draw2D() after EndMode3D and before HUD.
// ---------------------------------------------------------------------------
class ScreenFX {
public:
    ScreenFX();
    ~ScreenFX() = default;

    // Initialise (call once after InitWindow / OpenGL context is current).
    void Init();

    // Call once per frame during gameplay.
    // hp: current prey HP (used to detect HP decrease -> hit flash)
    // universeId: current universe (used to detect universe change -> switch effect)
    // speed: current prey speed (used for vignette strength and FOV pulse)
    void Update(float dt, int hp, int universeId, float speed);

    // Draw all 2D screen effects after EndMode3D and before HUD.
    void Draw2D() const;

    // Quality level (LOW/MEDIUM/HIGH). F2 cycles through them.
    void SetQuality(int level);
    int GetQuality() const { return m_quality; }
    const char* GetQualityName() const;

    // Apply a brief FOV pulse to the camera (max +8 degrees).
    // Returns the FOV offset to add for the current frame (0 when not active).
    float GetFovPulse() const;

private:
    int m_quality;                 // 0=LOW, 1=MEDIUM, 2=HIGH
    float m_hitFlashTimer;         // counts down, >0 means active
    int m_lastHp;                  // for HP-decrease detection
    float m_switchTimer;           // counts down, >0 means active
    int m_lastUniverseId;          // for universe-change detection
    float m_speed;                 // current speed (for vignette strength)
    Texture2D m_vignetteTex;       // generated once at startup
    bool m_vignetteReady;

    // FPS-based auto-downgrade
    int m_lowFpsFrameCount;
    float m_lowFpsAccum;

    void GenerateVignette();
    void DrawHitFlash() const;
    void DrawSwitchEffect() const;
    void DrawVignette(float speed) const;
};
