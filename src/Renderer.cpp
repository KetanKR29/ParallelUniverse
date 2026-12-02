#include "Renderer.h"

#include <cmath>

#include "rlgl.h"

namespace {

float Lerp(float a, float b, float t) { return a + (b - a) * t; }

float Clamp01(float v) {
    if (v < 0.0f) return 0.0f;
    if (v > 1.0f) return 1.0f;
    return v;
}

Vector3 LerpVector(Vector3 a, Vector3 b, float t) {
    t = Clamp01(t);
    return {Lerp(a.x, b.x, t), Lerp(a.y, b.y, t), Lerp(a.z, b.z, t)};
}

Color ToColor(Vector3 v) {
    return Color{static_cast<unsigned char>(v.x * 255.0f),
                 static_cast<unsigned char>(v.y * 255.0f),
                 static_cast<unsigned char>(v.z * 255.0f), 255};
}

// Deterministic 0..1 random from a seed (clouds/stars stay in fixed places,
// only drift/twinkle over time — no per-frame re-randomisation).
float SeededRandom(unsigned int seed) {
    seed = seed * 1664525u + 1013904223u;
    unsigned int x = seed ^ (seed >> 16);
    x = x * 2246822519u;
    x = x ^ (x >> 13);
    return static_cast<float>(x & 0x00FFFFFFu) /
           static_cast<float>(0x01000000u);
}

} // namespace

Renderer::Renderer() = default;
Renderer::~Renderer() = default;

// Set camera Z for sky parallax (called by Game each frame).
void Renderer::SetCameraZ(float z) { m_cameraZ = z; }

Vector3 Renderer::SkyTop(Config::Universe u) const {
    return (u == Config::Universe::TWO) ? VisualConfig::Sky::SkyTopU2
                                        : VisualConfig::Sky::SkyTopU1;
}

Vector3 Renderer::SkyHorizon(Config::Universe u) const {
    return (u == Config::Universe::TWO) ? VisualConfig::Sky::SkyHorizonU2
                                        : VisualConfig::Sky::SkyHorizonU1;
}

Vector3 Renderer::SunColourScaled(Config::Universe u) const {
    Vector3 base = (u == Config::Universe::TWO) ? VisualConfig::Light::SunColourU2
                                                : VisualConfig::Light::SunColourU1;
    float intensity = (u == Config::Universe::TWO) ? VisualConfig::Light::SunIntensityU2
                                                   : VisualConfig::Light::SunIntensityU1;
    return {base.x * intensity, base.y * intensity, base.z * intensity};
}

Color Renderer::ToColor(Vector3 v) const {
    return Color{static_cast<unsigned char>(v.x * 255.0f),
                 static_cast<unsigned char>(v.y * 255.0f),
                 static_cast<unsigned char>(v.z * 255.0f), 255};
}

void Renderer::DrawSky(Config::Universe current, Config::Universe target,
                       float blend) const {
    float b = Clamp01(blend);

    // Draw the sky with depth writes disabled so it never occludes the 3D
    // scene drawn afterwards.
    rlDisableDepthMask();

    // Vertical gradient sky, lerped between universes during a switch.
    Color top = ToColor(LerpVector(SkyTop(current), SkyTop(target), b));
    Color horizon =
        ToColor(LerpVector(SkyHorizon(current), SkyHorizon(target), b));
    DrawRectangleGradientV(0, 0, GetScreenWidth(), GetScreenHeight(), top,
                           horizon);

    int cx = static_cast<int>(GetScreenWidth() * 0.82f);
    int cy = static_cast<int>(GetScreenHeight() * 0.22f);

    // Sun (U1) / moon (U2) disc, cross-faded during a switch.
    Color sun = ToColor(SunColourScaled(current));
    Color moon = {230, 230, 240, 255};

    float sunAlpha = 1.0f - b;
    float moonAlpha = b;

    float sunRadius = VisualConfig::Sky::SunDiscRadius;
    float moonRadius = VisualConfig::Sky::MoonDiscRadius;

    if (sunAlpha > 0.0f) {
        DrawCircle(cx, cy, sunRadius * 2.5f, Fade(sun, 0.35f * sunAlpha));  // glow
        DrawCircle(cx, cy, sunRadius, Fade(sun, sunAlpha));
    }
    if (moonAlpha > 0.0f) {
        DrawCircle(cx, cy, moonRadius * 2.0f, Fade(moon, 0.25f * moonAlpha));
        DrawCircle(cx, cy, moonRadius, Fade(moon, moonAlpha));
    }

    // ---- Sky details: clouds (U1) / stars + aurora (U2) ----
    // All 2D screen-space overlays drawn before BeginMode3D — no depth
    // buffer, no fog, no lighting shader. Cannot wash out the road.
    float time = GetTime();

    if (current == Config::Universe::ONE && sunAlpha > 0.0f) {
        // Slow-drifting clouds, fixed positions (seeded), only drift over time
        int cloudCount = VisualConfig::Sky::CloudCount;
        float cloudSpeed = VisualConfig::Sky::CloudSpeed;
        float cloudW = VisualConfig::Sky::CloudWidth;
        float cloudH = VisualConfig::Sky::CloudHeight;
        for (int i = 0; i < cloudCount; ++i) {
            unsigned int seed =
                VisualConfig::Props::PropSeed + static_cast<unsigned int>(i) * 1009u;
            float rx = SeededRandom(seed);
            float ry = SeededRandom(seed + 1u);
            float rs = SeededRandom(seed + 2u);
            // Drift horizontally, wrap around screen
            float cxCloud = std::fmodf(rx * static_cast<float>(GetScreenWidth()) +
                                       time * cloudSpeed * 10.0f * (0.5f + rs),
                                       static_cast<float>(GetScreenWidth()));
            float cyCloud = ry * static_cast<float>(GetScreenHeight()) * 0.5f +
                            static_cast<float>(GetScreenHeight()) * 0.1f;
            float scale = 0.6f + rs * 0.8f;
            Color cloudColour = Fade({255, 255, 255, 255},
                                     90.0f * sunAlpha * (0.5f + rs * 0.5f));
            DrawRectangle(static_cast<int>(cxCloud - cloudW * scale * 0.5f),
                          static_cast<int>(cyCloud - cloudH * scale * 0.5f),
                          static_cast<int>(cloudW * scale),
                          static_cast<int>(cloudH * scale), cloudColour);
        }
    }

    if (current == Config::Universe::TWO && moonAlpha > 0.0f) {
        // Static starfield (seeded positions, slow twinkle)
        int starCount = VisualConfig::Sky::StarCount;
        for (int i = 0; i < starCount; ++i) {
            unsigned int seed =
                VisualConfig::Props::PropSeed + static_cast<unsigned int>(i) * 7919u + 5000u;
            float rx = SeededRandom(seed);
            float ry = SeededRandom(seed + 1u);
            float rs = SeededRandom(seed + 2u);
            float twinkle =
                0.5f + 0.5f * std::sinf(time * (2.0f + rs * 3.0f) + rs);
            int sx = static_cast<int>(rx * static_cast<float>(GetScreenWidth()));
            int sy = static_cast<int>(ry * static_cast<float>(GetScreenHeight()));
            Color starColour = Fade({255, 255, 240, 255},
                                    150.0f * moonAlpha * twinkle);
            DrawPixel(sx, sy, starColour);
        }

        // Aurora bands: slow vertical curtains cross-fading with the switch
        int bandCount = static_cast<int>(VisualConfig::Sky::AuroraBandCount);
        float auroraSpeed = VisualConfig::Sky::AuroraSpeed;
        for (int i = 0; i < bandCount; ++i) {
            unsigned int seed =
                VisualConfig::Props::PropSeed + static_cast<unsigned int>(i) * 1031u + 9000u;
            float rx = SeededRandom(seed);
            float ry = SeededRandom(seed + 1u);
            float rs = SeededRandom(seed + 2u);
            float bandX = rx * static_cast<float>(GetScreenWidth());
            float bandW = 60.0f + rs * 120.0f;
            float phase = time * auroraSpeed + rs * 6.0f;
            float height = 100.0f + 200.0f * std::fabsf(std::sinf(phase));
            float yStart = ry * static_cast<float>(GetScreenHeight()) * 0.3f;
            Color auroraBase = {static_cast<unsigned char>(120 + rs * 135),
                                static_cast<unsigned char>(10 + rs * 40),
                                static_cast<unsigned char>(200 + rs * 55), 255};
            Color bandColour = Fade(auroraBase,
                                    60.0f * moonAlpha * (0.4f + rs * 0.6f));
            // Vertical gradient: bright at top, fading down
            DrawRectangleGradientV(static_cast<int>(bandX - bandW * 0.5f),
                                   static_cast<int>(yStart),
                                   static_cast<int>(bandW),
                                   static_cast<int>(height),
                                   bandColour,
                                   Fade(auroraBase, 5.0f * moonAlpha));
        }
    }

    // ---- Distant mountains: silhouette layers parallax-scrolling ----
    // Drawn as 2D screen-space silhouettes at the horizon — no depth buffer,
    // no fog, no lighting. Parallax factor per layer: farther layers move
    // slower as the camera travels, giving depth without washing out the road.
    float screenW = static_cast<float>(GetScreenWidth());
    float screenH = static_cast<float>(GetScreenHeight());
    float horizonY = screenH * 0.45f;  // mountains sit just above horizon
    Color mountainColour =
        (current == Config::Universe::TWO)
            ? VisualConfig::Sky::MountainColorU2
            : VisualConfig::Sky::MountainColorU1;
    // Cross-fade mountain colour during a universe switch
    float mountainAlpha = (current == Config::Universe::TWO) ? moonAlpha : sunAlpha;
    mountainColour.a = static_cast<unsigned char>(255.0f * mountainAlpha);

    // Use camera Z to drive parallax: as prey moves forward (-Z), mountains
    // scroll horizontally at layer-dependent speed. Seed each layer so peaks
    // are fixed and only shift with parallax.
    for (int layer = 0; layer < VisualConfig::Sky::MountainLayerCount; ++layer) {
        float parallax = VisualConfig::Sky::MountainParallax[layer];
        float layerHeight =
            (current == Config::Universe::TWO)
                ? VisualConfig::Sky::MountainBaseHeightU2
                : VisualConfig::Sky::MountainBaseHeightU1;
        layerHeight *= (0.8f + 0.2f * layer);  // farther layers slightly shorter

        // Offset based on camera travel: more negative camZ = further forward
        // in world; scroll mountains opposite (positive X) at parallax rate.
        float scrollX = -m_cameraZ * parallax * 0.5f;
        // Wrap scroll so the pattern is continuous
        float wrapW = screenW * 1.5f;
        scrollX = std::fmodf(scrollX, wrapW);
        if (scrollX < 0.0f) scrollX += wrapW;

        // Seed peaks deterministically per layer
        unsigned int baseSeed =
            VisualConfig::Props::PropSeed + static_cast<unsigned int>(layer) * 2027u;

        int peakCount = 6 + layer * 2;  // more peaks on nearer layers
        float peakWidth = screenW * 1.2f / static_cast<float>(peakCount);
        for (int p = 0; p < peakCount; ++p) {
            unsigned int seed = baseSeed + static_cast<unsigned int>(p) * 1013u;
            float rx = SeededRandom(seed);
            float rs = SeededRandom(seed + 1u);
            // Peak X position, shifted by scroll
            float px = p * peakWidth - scrollX + rs * peakWidth * 0.3f;
            // Wrap horizontally for seamless tiling
            if (px < -peakWidth) px += wrapW + peakWidth;
            if (px > screenW + peakWidth) px -= wrapW + peakWidth;
            if (px < -peakWidth || px > screenW + peakWidth) continue;

            // Peak height varies per peak
            float height = layerHeight * (0.6f + rs * 0.6f);
            // Small random height jitter over time for a "breathing" feel? No —
            // keep static peaks; only parallax moves them.
            float py = horizonY;

            // Draw mountain peak as a triangle silhouette rising UP from
            // the horizon line (smaller Y = higher on screen).
            DrawTriangle({px - peakWidth * 0.5f, py},            // base left at horizon
                         {px, py - height},                      // apex above horizon
                         {px + peakWidth * 0.5f, py},            // base right at horizon
                         mountainColour);
        }
    }

    rlEnableDepthMask();
}

void Renderer::BeginScene(const Camera3D& camera, Config::Universe /*current*/,
                          Config::Universe /*target*/, float /*blend*/) {
    BeginMode3D(camera);
}

void Renderer::EndScene3D() { EndMode3D(); }
