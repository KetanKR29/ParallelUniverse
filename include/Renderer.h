#pragma once

#include "Config.h"
#include "VisualConfig.h"
#include "raylib.h"

// ---------------------------------------------------------------------------
// Renderer: draws the 2D sky background (gradient + sun/moon disc) and owns
// the default 3D pipeline entry/exit. No custom shaders, no textures, no fog.
// The lit GLSL shader was removed because it produced white/washed-out road
// and ground rendering; all 3D now uses raylib's default immediate pipeline
// with hand-picked vertex colours (see VisualDraw).
// ---------------------------------------------------------------------------
class Renderer {
public:
    Renderer();
    ~Renderer();

    // Initialise (no shader/texture to load now; kept for interface stability).
    bool Init(int /*width*/, int /*height*/) { return true; }
    void Shutdown() {}

    bool LitReady() const { return false; }  // no lit shader anymore
    bool LightingEnabled() const { return false; }
    void SetLightingEnabled(bool /*enabled*/) {}  // no-op (no lighting shader)

    // No textures owned by the renderer anymore.
    unsigned int RoadTexture() const { return 0; }
    unsigned int GrassTexture() const { return 0; }
    unsigned int GroundGridTexture() const { return 0; }

    // Debug visualisation mode (F5) removed; kept as no-op for API stability.
    int GetDebugMode() const { return 0; }
    void SetDebugMode(int /*mode*/) {}

    // 2D sky background: vertical gradient + sun (U1) or moon (U2) disc,
    // cross-faded during a universe switch. Call before BeginMode3D.
    void DrawSky(Config::Universe current, Config::Universe target,
                 float blend) const;

    // Begin the 3D scene: just BeginMode3D (no shader).
    void BeginScene(const Camera3D& camera, Config::Universe current,
                    Config::Universe target, float blend);
    // End the 3D scene: just EndMode3D.
    void EndScene3D();

    // Fog is removed entirely; these are no-ops kept for call-site stability.
    void SetFogEnabled(int /*enabled*/) {}

    // Set camera Z for sky parallax (called by Game each frame).
    void SetCameraZ(float z);

private:
    Vector3 SkyTop(Config::Universe u) const;
    Vector3 SkyHorizon(Config::Universe u) const;
    Vector3 SunColourScaled(Config::Universe u) const;
    Color ToColor(Vector3 v) const;

    // Camera Z for sky parallax (set by Game each frame).
    float m_cameraZ = 0.0f;
};
