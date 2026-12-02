#pragma once

#include "raylib.h"

namespace VisualConfig {

// ---------------------------------------------------------------------------
// Quality settings (toggled with F2). LOW disables expensive effects.
// ---------------------------------------------------------------------------
enum class Quality { LOW, MEDIUM, HIGH };

inline Quality& CurrentQuality() {
    static Quality q = Quality::MEDIUM;
    return q;
}

inline bool IsLow() { return CurrentQuality() == Quality::LOW; }
inline bool IsMedium() { return CurrentQuality() == Quality::MEDIUM; }
inline bool IsHigh() { return CurrentQuality() == Quality::HIGH; }

// ---------------------------------------------------------------------------
// Lighting / shading
// ---------------------------------------------------------------------------
namespace Light {
    constexpr float SunIntensityU1 = 1.0f;
    constexpr float SunIntensityU2 = 0.6f;
    constexpr Vector3 SunDirection = {0.4f, -0.8f, -0.3f}; // directional sun

    constexpr float AmbientStrengthU1 = 0.55f;
    constexpr float AmbientStrengthU2 = 0.45f;

    constexpr Vector3 AmbientU1 = {0.6f, 0.75f, 0.9f};   // bright blue sky ambient
    constexpr Vector3 AmbientU2 = {0.35f, 0.1f, 0.45f};  // purple dusk ambient

    constexpr Vector3 SunColourU1 = {1.0f, 0.9f, 0.7f};  // warm sun
    constexpr Vector3 SunColourU2 = {1.0f, 0.5f, 0.1f};  // orange neon sun

    constexpr float FogStartU1 = 60.0f;
    constexpr float FogEndU1 = 260.0f;
    constexpr float FogStartU2 = 40.0f;
    constexpr float FogEndU2 = 200.0f;
} // namespace Light

// ---------------------------------------------------------------------------
// Sky / horizon
// ---------------------------------------------------------------------------
namespace Sky {
    constexpr int SkyDomeSegments = 48;
    constexpr float SkyRadius = 500.0f;

    // Universe 1: bright blue day
    constexpr Vector3 SkyTopU1 = {0.3f, 0.6f, 1.0f};
    constexpr Vector3 SkyHorizonU1 = {0.75f, 0.9f, 1.0f};

    // Universe 2: purple/orange dusk
    constexpr Vector3 SkyTopU2 = {0.35f, 0.1f, 0.55f};
    constexpr Vector3 SkyHorizonU2 = {0.9f, 0.4f, 0.2f};

    constexpr float SunDiscRadius = 8.0f;
    constexpr float MoonDiscRadius = 6.0f;
    constexpr float SunGlowRadius = 45.0f;

    // Clouds (U1)
    constexpr int CloudCount = 10;
    constexpr float CloudSpeed = 6.0f;
    constexpr float CloudWidth = 90.0f;
    constexpr float CloudHeight = 22.0f;
    constexpr float CloudDepth = 40.0f;

    // Stars / aurora (U2)
    constexpr int StarCount = 150;
    constexpr float AuroraBandCount = 3.0f;
    constexpr float AuroraSpeed = 1.5f;

    // Distant mountains / skyline silhouettes
    constexpr int MountainLayerCount = 3;
    constexpr float MountainParallax[MountainLayerCount] = {0.05f, 0.12f, 0.22f};
    constexpr float MountainBaseHeightU1 = 140.0f;  // taller, more visible
    constexpr float MountainBaseHeightU2 = 110.0f;  // taller, more visible
    constexpr Color MountainColorU1 = {40, 50, 70, 255};    // darker slate grey-blue
    constexpr Color MountainColorU2 = {35, 10, 45, 255};    // darker purple
} // namespace Sky

// ---------------------------------------------------------------------------
// Road
// ---------------------------------------------------------------------------
namespace Road {
    constexpr int RoadTextureSize = 256;
    constexpr float EdgeGlowU2 = 0.6f;   // neon lane line glow strength
    constexpr float DividerGlowU2 = 0.35f;
    constexpr float BarrierEmissiveTop = 0.35f;
    constexpr float BarrierReflectiveStrip = 0.5f;

    // Quality-independent colours (used for both lit and unlit paths)
    constexpr Color RoadSurfaceU1 = {55, 55, 60, 255};    // dark asphalt
    constexpr Color RoadSurfaceU2 = {30, 10, 30, 255};    // dark purple asphalt
    constexpr Color LaneDividerU1 = {220, 220, 220, 255}; // white
    constexpr Color LaneDividerU2 = {255, 0, 255, 255};   // magenta neon
    constexpr Color EdgeLineU1 = {255, 255, 0, 255};      // yellow
    constexpr Color EdgeLineU2 = {255, 255, 0, 255};      // yellow
    constexpr Color GrassU1 = {70, 140, 70, 255};         // green grass
    constexpr Color GrassU2 = {20, 5, 20, 255};           // dark purple ground
    constexpr Color NeonGlowU2 = {255, 0, 255, 255};      // neon magic
} // namespace Road

// ---------------------------------------------------------------------------
// Props (roadside)
// ---------------------------------------------------------------------------
namespace Props {
    // Density per universe (controls how many props are drawn)
    constexpr int DensityU1 = 14;   // trees, lamp posts, signs, rocks
    constexpr int DensityU2 = 18;   // neon pylons, crystals, floating shards
    constexpr int DensityLow = 6;   // LOW quality

    constexpr float PropSpawnAhead = 120.0f;
    constexpr float PropDespawnBehind = 40.0f;
    constexpr float PropMinSpacing = 18.0f;

    // Seeded variation (deterministic per segment index)
    constexpr float PropScaleMin = 0.75f;
    constexpr float PropScaleMax = 1.35f;
    constexpr unsigned int PropSeed = 20240613u;

    // Tree
    constexpr float TreeTrunkRadius = 0.18f;
    constexpr float TreeTrunkHeight = 2.6f;
    constexpr float TreeFoliageRadius = 0.9f;
    constexpr int TreeFoliageSlices = 8;

    // Lamp post
    constexpr float LampPoleRadius = 0.07f;
    constexpr float LampPoleHeight = 3.4f;
    constexpr float LampHeadRadius = 0.22f;

    // Sign
    constexpr float SignPostRadius = 0.09f;
    constexpr float SignPostHeight = 2.2f;
    constexpr float SignWidth = 1.1f;
    constexpr float SignHeight = 0.6f;

    // Rock
    constexpr float RockRadiusMin = 0.4f;
    constexpr float RockRadiusMax = 0.9f;
    constexpr int RockSlices = 7;

    // U2 neon pylon
    constexpr float PylonRadius = 0.12f;
    constexpr float PylonHeight = 4.2f;
    constexpr float PylonGlowRadius = 0.5f;

    // U2 crystal
    constexpr float CrystalHeight = 1.6f;
    constexpr float CrystalRadius = 0.28f;
    constexpr int CrystalSlices = 6;

    // U2 floating shard
    constexpr float ShardSizeMin = 0.4f;
    constexpr float ShardSizeMax = 1.0f;
    constexpr float ShardBobHeight = 0.45f;
    constexpr float ShardBobSpeed = 2.0f;
} // namespace Props

// ---------------------------------------------------------------------------
// Cars
// ---------------------------------------------------------------------------
namespace Car {
    // Visual dimensions (collision bounds in Config.h unchanged)
    constexpr float BodyLength = 4.0f;
    constexpr float BodyWidth = 2.0f;
    constexpr float BodyHeight = 1.0f;

    constexpr float HoodLength = 1.3f;
    constexpr float WindshieldHeight = 0.6f;
    constexpr float RoofLength = 1.1f;

    constexpr float WheelRadius = 0.55f;
    constexpr float WheelWidth = 0.35f;
    constexpr float WheelRimRadius = 0.30f;
    constexpr int WheelSlices = 12;

    constexpr float SpoilerWidth = 1.9f;
    constexpr float SpoilerHeight = 0.35f;
    constexpr float SpoilerDepth = 0.45f;

    constexpr float SideMirrorSize = 0.18f;

    constexpr float HeadlightWidth = 0.45f;
    constexpr float HeadlightHeight = 0.22f;
    constexpr float HeadlightDepth = 0.15f;
    constexpr float HeadlightGlow = 0.8f;

    constexpr float TaillightWidth = 0.4f;
    constexpr float TaillightHeight = 0.2f;
    constexpr float TaillightDepth = 0.12f;

    constexpr float UnderbodyGlow = 0.45f;   // prey underbody glow
    constexpr float HunterMuzzleEmissive = 0.7f;

    constexpr float ShadowRadius = 1.6f;
    constexpr float ShadowHeight = 0.06f;

    constexpr float SuspensionBounceFreq = 4.0f;
    constexpr float SuspensionBounceAmp = 0.05f;
    constexpr float BodyLeanMaxDeg = 6.0f;
} // namespace Car

// ---------------------------------------------------------------------------
// Obstacles / bullets / key
// ---------------------------------------------------------------------------
namespace Fx {
    // Bullet
    constexpr float BulletRadius = 0.14f;
    constexpr float BulletLength = 0.5f;
    constexpr float BulletTrailSegments = 6;
    constexpr float BulletTrailLength = 1.2f;
    constexpr float BulletGlow = 1.0f;

    // Impact
    constexpr float ImpactFlashRadius = 1.4f;
    constexpr float ShockwaveMaxRadius = 3.6f;
    constexpr float ShockwaveDuration = 0.25f;

    // Key
    constexpr float KeyHaloRadius = 1.1f;
    constexpr float KeyBeamRadius = 2.6f;
    constexpr float KeySparkleCount = 8.0f;
    constexpr float KeyLightBeamY = -1.2f;

    // Exhaust
    constexpr float ExhaustPuffRadius = 0.35f;
    constexpr float ExhaustPuffLife = 0.4f;
    constexpr int ExhaustMaxPuffs = 6;
} // namespace Fx

// ---------------------------------------------------------------------------
// Post-processing
// ---------------------------------------------------------------------------
namespace Post {
    constexpr bool BloomEnabled = true;
    constexpr float BloomThreshold = 0.85f;
    constexpr float BloomStrength = 1.1f;
    constexpr int BloomBlurPasses = 2;
    constexpr float BloomHalfScale = 0.5f;

    constexpr float VignetteStrength = 0.45f;
    constexpr float ChromaticAberrationHit = 0.012f;
    constexpr float ChromaticAberrationSwitch = 0.018f;
    constexpr float FilmGrain = 0.018f;

    constexpr float SpeedRadialBlurMax = 0.015f;
    constexpr float SpeedRadialBlurStart = 0.75f; // normalized speed

    constexpr float SwitchGlitchDuration = 0.6f;   // matches SWITCH_TRANSITION_TIME
    constexpr float SwitchGlitchStrength = 0.010f;
} // namespace Post

// ---------------------------------------------------------------------------
// Obstacle visuals (detailed shapes, visual only)
// ---------------------------------------------------------------------------
namespace Obstacle {
    constexpr Color BarrelOrange = {230, 110, 0, 255};
    constexpr Color BarrelWhite = {245, 245, 245, 255};
    constexpr Color ConeBody = {200, 80, 0, 255};
    constexpr Color ConeTip = {255, 150, 40, 255};
    constexpr Color BarricadeRed = {220, 40, 40, 255};
    constexpr Color BarricadeWhite = {245, 245, 245, 255};
    constexpr Color NeonOutlineU2 = {0, 255, 220, 100};
} // namespace Obstacle

// ---------------------------------------------------------------------------
// Bullet visuals
// ---------------------------------------------------------------------------
namespace Bullet {
    constexpr Color CoreU1 = {255, 220, 40, 255};
    constexpr Color CoreU2A = {255, 40, 255, 255};
    constexpr Color CoreU2B = {40, 220, 255, 255};
    constexpr int TrailSegments = 5;
    constexpr float TrailSpacing = 0.35f;
    constexpr float TrailLength = 0.9f;
} // namespace Bullet

// ---------------------------------------------------------------------------
// Key visuals
// ---------------------------------------------------------------------------
namespace Key {
    constexpr Color Gold = {255, 215, 0, 255};
    constexpr Color GoldDark = {200, 160, 0, 255};
    constexpr Color Halo = {255, 255, 160, 90};
    constexpr Color Beam = {255, 215, 0, 70};
    constexpr Color Sparkle = {255, 255, 255, 180};
} // namespace Key

// ---------------------------------------------------------------------------
// ScreenFX visuals (cheap glow and screen effects, no shaders)
// ---------------------------------------------------------------------------
namespace ScreenFX {
    // Hit flash
    constexpr float HitFlashAlpha = 90;     // ~0.35 alpha
    constexpr float HitFlashDuration = 0.25f;
    constexpr float HitFlashImpactAlpha = 180; // white impact frame alpha

    // Switch effect
    constexpr float SwitchDuration = 0.5f;
    constexpr int SwitchRingCount = 4;
    constexpr float SwitchRingMaxRadius = 700.0f;
    constexpr float FovPulseMax = 8.0f;

    // Vignette
    constexpr float VignetteAlpha = 70;     // base low alpha
    constexpr float VignetteSpeedAlphaAdd = 40; // alpha added at max speed

    // Quality
    constexpr float LowFpsThreshold = 45.0f;
    constexpr float LowFpsHoldSeconds = 3.0f;
} // namespace ScreenFX

// ---------------------------------------------------------------------------
// Screen shake (world-space camera jitter, applied by CameraController)
// ---------------------------------------------------------------------------
constexpr float ShakeDuration = 0.35f;   // seconds
constexpr float ShakeStrength = 0.5f;    // world units
constexpr float ShakeFrequency = 18.0f;  // oscillations per second

// ---------------------------------------------------------------------------
// UI visuals (menus, panels, buttons, fade transitions)
// ---------------------------------------------------------------------------
namespace UI {
    // Colours
    constexpr Color PanelBg = {20, 20, 30, 230};
    constexpr Color PanelBorder = {180, 160, 90, 255};
    constexpr Color TitleGlow = {255, 215, 0, 255};
    constexpr Color ButtonBg = {50, 50, 80, 200};
    constexpr Color ButtonHover = {100, 100, 140, 230};
    constexpr Color ButtonBorder = {120, 120, 180, 255};
    constexpr Color ButtonText = {180, 180, 200, 255};
    constexpr Color ButtonTextHover = {255, 255, 255, 255};
    constexpr Color DimOverlay = {0, 0, 0, 160};
    constexpr Color TextPrimary = {240, 240, 240, 255};
    constexpr Color TextDim = {150, 150, 170, 255};

    // Layout
    constexpr float PanelCornerRadius = 8.0f;
    constexpr float ButtonWidth = 320.0f;
    constexpr float ButtonHeight = 56.0f;
    constexpr float ButtonGap = 20.0f;
    constexpr float TitleFontSize = 64.0f;
    constexpr float SubtitleFontSize = 24.0f;
    constexpr float ButtonFontSize = 28.0f;

    // Animation
    constexpr float FadeTransitionTime = 0.3f;
    constexpr float MenuPaletteCycleSeconds = 8.0f;
    constexpr float TitlePulseSeconds = 2.0f;
} // namespace UI

} // namespace VisualConfig
