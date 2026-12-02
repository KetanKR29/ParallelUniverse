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

} // namespace

Renderer::Renderer() = default;
Renderer::~Renderer() = default;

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

    rlEnableDepthMask();
}

void Renderer::BeginScene(const Camera3D& camera, Config::Universe /*current*/,
                          Config::Universe /*target*/, float /*blend*/) {
    BeginMode3D(camera);
}

void Renderer::EndScene3D() { EndMode3D(); }
