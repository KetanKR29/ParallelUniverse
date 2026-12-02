#include "ScreenFX.h"

#include <cmath>

#include "VisualConfig.h"

ScreenFX::ScreenFX()
    : m_quality(1)                       // MEDIUM by default
    , m_hitFlashTimer(0.0f)
    , m_lastHp(3)
    , m_switchTimer(0.0f)
    , m_lastUniverseId(1)
    , m_speed(0.0f)
    , m_vignetteTex{0}
    , m_vignetteReady(false)
    , m_lowFpsFrameCount(0)
    , m_lowFpsAccum(0.0f) {}

void ScreenFX::Init() {
    GenerateVignette();
}

void ScreenFX::GenerateVignette() {
    // Radial gradient: lighter center, darker edges (classic vignette).
    Image vignette = GenImageGradientRadial(
        GetScreenWidth(), GetScreenHeight(), 0.6f,
        {220, 220, 220, 0},   // inner: bright center (alpha 0)
        {0, 0, 0, 200});      // outer: dark edges
    m_vignetteTex = LoadTextureFromImage(vignette);
    UnloadImage(vignette);
    m_vignetteReady = true;
}

void ScreenFX::Update(float dt, int hp, int universeId, float speed) {
    // ---- Hit flash: detect HP decrease ----
    if (hp < m_lastHp) {
        m_hitFlashTimer = VisualConfig::ScreenFX::HitFlashDuration;
    }
    m_lastHp = hp;
    if (m_hitFlashTimer > 0.0f) {
        m_hitFlashTimer -= dt;
        if (m_hitFlashTimer < 0.0f) m_hitFlashTimer = 0.0f;
    }

    // ---- Switch effect: detect universe change ----
    if (universeId != m_lastUniverseId) {
        m_switchTimer = VisualConfig::ScreenFX::SwitchDuration;
        m_lastUniverseId = universeId;
    }
    if (m_switchTimer > 0.0f) {
        m_switchTimer -= dt;
        if (m_switchTimer < 0.0f) m_switchTimer = 0.0f;
    }

    // ---- Quality auto-downgrade: if FPS < threshold for N seconds, drop one level ----
    m_speed = speed;
    float fps = GetFPS();
    if (fps < VisualConfig::ScreenFX::LowFpsThreshold) {
        m_lowFpsAccum += dt;
        if (m_lowFpsAccum >= VisualConfig::ScreenFX::LowFpsHoldSeconds) {
            if (m_quality > 0) {
                m_quality--;
            }
            m_lowFpsAccum = 0.0f;
        }
    } else {
        m_lowFpsAccum = 0.0f;
    }
}

void ScreenFX::SetQuality(int level) {
    if (level < 0) level = 0;
    if (level > 2) level = 2;
    m_quality = level;
}

const char* ScreenFX::GetQualityName() const {
    switch (m_quality) {
        case 0: return "LOW";
        case 1: return "MEDIUM";
        case 2: return "HIGH";
        default: return "MEDIUM";
    }
}

float ScreenFX::GetFovPulse() const {
    if (m_switchTimer <= 0.0f) return 0.0f;
    if (m_quality == 0) return 0.0f;  // LOW: no rings/FOV pulse
    float t = m_switchTimer / VisualConfig::ScreenFX::SwitchDuration;
    float progress = 1.0f - t;        // 0 -> 1 during the effect
    // Pulse up then down: sin(progress * PI)
    float pulse = std::sinf(progress * 3.141592f);
    return pulse * VisualConfig::ScreenFX::FovPulseMax;
}

void ScreenFX::DrawHitFlash() const {
    if (m_hitFlashTimer <= 0.0f) return;

    float t = m_hitFlashTimer / VisualConfig::ScreenFX::HitFlashDuration;
    // t = 1 at hit start, 0 at end

    // White impact frame at the very start of the hit (first ~20% of duration)
    if (t > 0.8f) {
        float impactProgress = (t - 0.8f) / 0.2f; // 0 -> 1 within impact window
        unsigned char impactAlpha =
            (unsigned char)(VisualConfig::ScreenFX::HitFlashImpactAlpha *
                            (1.0f - impactProgress));
        DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(),
                      {255, 255, 255, impactAlpha});
    }

    // Red afterglow that fades out over the full duration
    unsigned char afterglowAlpha =
        (unsigned char)(VisualConfig::ScreenFX::HitFlashAlpha * t);
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(),
                  {255, 0, 0, afterglowAlpha});
}

void ScreenFX::DrawSwitchEffect() const {
    if (m_switchTimer <= 0.0f) return;
    if (m_quality == 0) return;  // LOW: no switch flash/rings

    float t = m_switchTimer / VisualConfig::ScreenFX::SwitchDuration;
    float progress = 1.0f - t;  // 0 -> 1

    // Full-screen flash colour per target universe
    Color flashBase = (m_lastUniverseId == 2)
                          ? VisualConfig::Bullet::CoreU2A   // magenta (U2)
                          : VisualConfig::Bullet::CoreU1;   // yellow/orange (U1)
    unsigned char flashAlpha = (unsigned char)(120.0f * t);
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(),
                  {flashBase.r, flashBase.g, flashBase.b, flashAlpha});

    // Expanding rings from screen center (HIGH only for rings; MEDIUM gets
    // the full-screen flash but not the rings)
    bool drawRings = (m_quality == 2);
    if (drawRings) {
        int cx = GetScreenWidth() / 2;
        int cy = GetScreenHeight() / 2;
        float maxRadius =
            VisualConfig::ScreenFX::SwitchRingMaxRadius;
        for (int i = 0; i < VisualConfig::ScreenFX::SwitchRingCount; i++) {
            float offset = i * 0.18f;
            float ringProgress = progress - offset;
            if (ringProgress <= 0.0f || ringProgress > 1.0f) continue;
            float radius = maxRadius * ringProgress;
            unsigned char ringAlpha =
                (unsigned char)(140.0f * t * (1.0f - ringProgress));
            DrawCircleLines(cx, cy, radius,
                            {255, 255, 255, ringAlpha});
        }
    }
}

void ScreenFX::DrawVignette(float /*speed*/) const {
    if (m_quality == 0) return;  // LOW: no vignette
    if (!m_vignetteReady) return;

    float speedNorm = m_speed / 40.0f;  // MAX_SPEED
    if (speedNorm > 1.0f) speedNorm = 1.0f;
    unsigned char alpha =
        (unsigned char)(VisualConfig::ScreenFX::VignetteAlpha +
                        speedNorm * VisualConfig::ScreenFX::VignetteSpeedAlphaAdd);
    if (alpha > 255) alpha = 255;

    DrawTexture(m_vignetteTex, 0, 0,
                {255, 255, 255, alpha});
}

void ScreenFX::Draw2D() const {
    // Draw order: vignette (background), switch effect, hit flash (on top).
    DrawVignette(0.0f);  // speed passed by caller via member; here use stored
    DrawSwitchEffect();
    DrawHitFlash();
}
