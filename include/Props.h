#pragma once

#include "Config.h"
#include "Track.h"
#include "VisualConfig.h"
#include "raylib.h"
#include <vector>

// ---------------------------------------------------------------------------
// Props: roadside scenery attached to track segments so it recycles with them.
// All drawing is visual-only: no collision, no gameplay dependency.
// Uses low-poly primitives and seeded random variation (scale, rotation, side).
// ---------------------------------------------------------------------------
struct PropInstance {
    int type;          // 0..3 U1 (tree,lamp,sign,rock) / 0..2 U2 (pylon,crystal,shard)
    Vector3 position;  // world position
    float rotation;    // yaw in degrees
    float scale;       // uniform scale
    float bobPhase;    // phase offset for floating shards
};

struct SegmentProps {
    float zStart = 0.0f;
    float zEnd = 0.0f;
    std::vector<PropInstance> props;
};

class Props {
public:
    Props();
    ~Props();

    // Initialise. Must be called after InitWindow / while an OpenGL context
    // is current.
    bool Init(int width, int height);
    void Shutdown();

    // Regenerate props for any segment whose Z range changed (recycling).
    // Call after Track::Update each frame.
    void UpdateSegments(const std::vector<TrackSegment>& segments,
                        Config::Universe u);

    // Draw all props for the given universe. Lit shader must be active.
    void Draw(Config::Universe u, float cameraZ, float blend) const;

    int PropCount() const { return m_propCount; }

private:
    std::vector<SegmentProps> m_segmentProps;

    int m_propCount;

    float SeededRandom(unsigned int seed) const;

    // Per-prop draw helpers (lit shader active)
    void DrawTree(const PropInstance& p, Config::Universe u, float blend) const;
    void DrawLampPost(const PropInstance& p, Config::Universe u, float blend) const;
    void DrawSign(const PropInstance& p, Config::Universe u, float blend) const;
    void DrawRock(const PropInstance& p, Config::Universe u, float blend) const;
    void DrawNeonPylon(const PropInstance& p, Config::Universe u, float blend) const;
    void DrawCrystal(const PropInstance& p, Config::Universe u, float blend) const;
    void DrawFloatingShard(const PropInstance& p, Config::Universe u,
                           float blend, float time) const;

    void GenerateSegmentProps(SegmentProps& seg, Config::Universe u) const;
};
