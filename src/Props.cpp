#include "Props.h"

#include <cmath>

#include "rlgl.h"

namespace {

float Lerp(float a, float b, float t) { return a + (b - a) * t; }

float Clamp01(float v) {
    if (v < 0.0f) return 0.0f;
    if (v > 1.0f) return 1.0f;
    return v;
}

} // namespace

// ---------------------------------------------------------------------------
// Props implementation
// ---------------------------------------------------------------------------

Props::Props() {
    m_propCount = 0;
}

Props::~Props() {
    Shutdown();
}

bool Props::Init(int /*width*/, int /*height*/) {
    // Props use low-poly primitives only; no textures to load.
    return true;
}

void Props::Shutdown() {
    // Nothing to unload (primitives only).
}

float Props::SeededRandom(unsigned int seed) const {
    seed = seed * 1664525u + 1013904223u;
    unsigned int x = seed ^ (seed >> 16);
    x = x * 2246822519u;
    x = x ^ (x >> 13);
    return static_cast<float>(x & 0x00FFFFFFu) / static_cast<float>(0x01000000u);
}

void Props::GenerateSegmentProps(SegmentProps& seg, Config::Universe u) const {
    seg.props.clear();

    int density = (u == Config::Universe::TWO) ? VisualConfig::Props::DensityU2
                                                : VisualConfig::Props::DensityU1;
    if (VisualConfig::IsLow()) density = VisualConfig::Props::DensityLow;
    if (density <= 0) return;

    unsigned int baseSeed = VisualConfig::Props::PropSeed +
                            static_cast<unsigned int>(std::abs(seg.zStart) * 10.0f);

    int propCount = 0;
    float segmentLength = seg.zStart - seg.zEnd;
    int propsPerSegment = density / 60; // ~1 per 60 segments scaled by density
    if (propsPerSegment < 1) propsPerSegment = 1;

    // Prop "lane" positions outside the barriers (|x| >= 14.5, at least 8
    // units outside barriers at +/-6.5).
    float sideX[2] = {15.0f, -15.0f};

    for (int i = 0; i < propsPerSegment; i++) {
        unsigned int s = baseSeed + static_cast<unsigned int>(i) * 7919u;
        float r = SeededRandom(s);

        // Which side of the road?
        unsigned int s2 = s + 1u;
        int side = (SeededRandom(s2) > 0.5f) ? 0 : 1;
        float x = sideX[side] + (SeededRandom(s + 2u) - 0.5f) * 4.0f;

        // Z position within the segment.
        unsigned int s3 = s + 2u;
        float zOffset = SeededRandom(s3) * segmentLength;
        float z = seg.zStart - zOffset;

        // Type by universe.
        int type;
        if (u == Config::Universe::TWO) {
            type = static_cast<int>(SeededRandom(s + 3u) * 3.0f);
            if (type > 2) type = 2;
        } else {
            type = static_cast<int>(SeededRandom(s + 3u) * 4.0f);
            if (type > 3) type = 3;
        }

        // Scale variation.
        unsigned int s4 = s + 4u;
        float scale = VisualConfig::Props::PropScaleMin +
                      SeededRandom(s4) *
                          (VisualConfig::Props::PropScaleMax -
                           VisualConfig::Props::PropScaleMin);

        // Rotation.
        unsigned int s5 = s + 5u;
        float rotation = SeededRandom(s5) * 360.0f;

        // Bob phase for floating shards.
        unsigned int s6 = s + 6u;
        float bobPhase = SeededRandom(s6) * 6.28318f;

        PropInstance prop;
        prop.type = type;
        prop.position = {x, 0.0f, z};
        prop.rotation = rotation;
        prop.scale = scale;
        prop.bobPhase = bobPhase;
        seg.props.push_back(prop);
        propCount++;
    }
}

void Props::UpdateSegments(const std::vector<TrackSegment>& segments,
                           Config::Universe u) {
    // Ensure storage matches segment count.
    if (static_cast<int>(m_segmentProps.size()) !=
        static_cast<int>(segments.size())) {
        m_segmentProps.resize(segments.size());
    }

    m_propCount = 0;
    for (size_t i = 0; i < segments.size(); i++) {
        SegmentProps& sp = m_segmentProps[i];
        if (sp.zStart != segments[i].zStart || sp.zEnd != segments[i].zEnd) {
            sp.zStart = segments[i].zStart;
            sp.zEnd = segments[i].zEnd;
            GenerateSegmentProps(sp, u);
        }
        m_propCount += static_cast<int>(sp.props.size());
    }
}

void Props::Draw(Config::Universe u, float cameraZ, float blend) const {
    float b = Clamp01(blend);
    float time = GetTime();

    // Choose ground texture for props based on universe (visual tint only;
    // props themselves are unlit-coloured primitives drawn under the lit
    // shader so fog/lighting still applies).
    for (const auto& sp : m_segmentProps) {
        for (const auto& p : sp.props) {
            // Distance-based cull: skip props far behind the camera.
            float dist = cameraZ - p.position.z;
            if (dist > 220.0f) continue; // behind camera + fog range
            if (p.position.z - cameraZ > 160.0f) continue; // too far ahead

            if (u == Config::Universe::TWO) {
                switch (p.type) {
                    case 0: DrawNeonPylon(p, u, b); break;
                    case 1: DrawCrystal(p, u, b); break;
                    case 2: DrawFloatingShard(p, u, b, time); break;
                }
            } else {
                switch (p.type) {
                    case 0: DrawTree(p, u, b); break;
                    case 1: DrawLampPost(p, u, b); break;
                    case 2: DrawSign(p, u, b); break;
                    case 3: DrawRock(p, u, b); break;
                }
            }
        }
    }
}

// ---------------------------------------------------------------------------
// U1 props
// ---------------------------------------------------------------------------

void Props::DrawTree(const PropInstance& p, Config::Universe /*u*/,
                     float /*blend*/) const {
    float trunkY = VisualConfig::Props::TreeTrunkHeight * 0.5f;
    float trunkRad = VisualConfig::Props::TreeTrunkRadius * p.scale;
    float trunkH = VisualConfig::Props::TreeTrunkHeight * p.scale;
    float foliageRad = VisualConfig::Props::TreeFoliageRadius * p.scale;

    Vector3 trunkPos = {p.position.x, p.position.y + trunkY, p.position.z};
    DrawCylinder(trunkPos, trunkRad, trunkRad, trunkH,
                 VisualConfig::Props::TreeFoliageSlices, {101, 67, 33, 255});

    Vector3 foliagePos = {p.position.x, p.position.y + trunkH + foliageRad * 0.5f,
                          p.position.z};
    DrawCylinder(foliagePos, foliageRad * 0.9f, foliageRad * 0.3f,
                 foliageRad * 2.0f, VisualConfig::Props::TreeFoliageSlices,
                 {34, 139, 34, 255});
}

void Props::DrawLampPost(const PropInstance& p, Config::Universe u,
                         float /*blend*/) const {
    float poleRad = VisualConfig::Props::LampPoleRadius * p.scale;
    float poleH = VisualConfig::Props::LampPoleHeight * p.scale;
    float headRad = VisualConfig::Props::LampHeadRadius * p.scale;

    Vector3 polePos = {p.position.x, p.position.y + poleH * 0.5f, p.position.z};
    Color poleColour =
        (u == Config::Universe::TWO) ? VisualConfig::Road::NeonGlowU2 : Color{160, 160, 170, 255};
    DrawCylinder(polePos, poleRad, poleRad, poleH, 8, poleColour);

    Vector3 headPos = {p.position.x, p.position.y + poleH, p.position.z};
    Color headColour =
        (u == Config::Universe::TWO) ? VisualConfig::Road::NeonGlowU2 : Color{255, 220, 100, 255};
    DrawSphere(headPos, headRad, headColour);
}

void Props::DrawSign(const PropInstance& p, Config::Universe /*u*/,
                     float /*blend*/) const {
    float postRad = VisualConfig::Props::SignPostRadius * p.scale;
    float postH = VisualConfig::Props::SignPostHeight * p.scale;
    float signW = VisualConfig::Props::SignWidth * p.scale;
    float signH = VisualConfig::Props::SignHeight * p.scale;

    Vector3 postPos = {p.position.x, p.position.y + postH * 0.5f, p.position.z};
    DrawCylinder(postPos, postRad, postRad, postH, 6, {140, 140, 150, 255});

    Vector3 signPos = {p.position.x, p.position.y + postH - signH * 0.5f - 0.1f,
                       p.position.z};
    rlPushMatrix();
    rlTranslatef(signPos.x, signPos.y, signPos.z);
    rlRotatef(p.rotation, 0.0f, 1.0f, 0.0f);
    DrawCube({0.0f, 0.0f, 0.0f}, signW, signH, 0.05f, {240, 240, 240, 255});
    rlPopMatrix();
}

void Props::DrawRock(const PropInstance& p, Config::Universe /*u*/,
                     float /*blend*/) const {
    float radius = (VisualConfig::Props::RockRadiusMin +
                    VisualConfig::Props::RockRadiusMax) *
                   0.5f * p.scale;
    int slices = VisualConfig::Props::RockSlices;
    Vector3 pos = {p.position.x, p.position.y + radius, p.position.z};
    DrawSphere(pos, radius, {120, 120, 125, 255});
    // Slightly darker cap for depth.
    Vector3 capPos = {p.position.x, p.position.y + radius * 1.4f, p.position.z};
    DrawSphere(capPos, radius * 0.6f, {90, 90, 95, 255});
}

// ---------------------------------------------------------------------------
// U2 props
// ---------------------------------------------------------------------------

void Props::DrawNeonPylon(const PropInstance& p, Config::Universe /*u*/,
                          float /*blend*/) const {
    float radius = VisualConfig::Props::PylonRadius * p.scale;
    float height = VisualConfig::Props::PylonHeight * p.scale;
    float glowRad = VisualConfig::Props::PylonGlowRadius * p.scale;

    Vector3 pos = {p.position.x, p.position.y + height * 0.5f, p.position.z};
    DrawCylinder(pos, radius, radius, height, 8, {200, 100, 255, 255});

    Vector3 glowPos = {p.position.x, p.position.y + height * 0.5f, p.position.z};
    DrawSphere(glowPos, glowRad, VisualConfig::Road::NeonGlowU2);
}

void Props::DrawCrystal(const PropInstance& p, Config::Universe /*u*/,
                        float /*blend*/) const {
    float height = VisualConfig::Props::CrystalHeight * p.scale;
    float radius = VisualConfig::Props::CrystalRadius * p.scale;
    int slices = VisualConfig::Props::CrystalSlices;

    Vector3 pos = {p.position.x, p.position.y + height * 0.5f, p.position.z};
    DrawCylinder(pos, radius, 0.0f, height, slices, {180, 120, 255, 255});
}

void Props::DrawFloatingShard(const PropInstance& p, Config::Universe /*u*/,
                              float /*blend*/, float time) const {
    float size = (VisualConfig::Props::ShardSizeMin +
                  VisualConfig::Props::ShardSizeMax) *
                 0.5f * p.scale;
    float bobH = VisualConfig::Props::ShardBobHeight;
    float bobSpeed = VisualConfig::Props::ShardBobSpeed;

    float bob = std::sinf(time * bobSpeed + p.bobPhase) * bobH;
    Vector3 pos = {p.position.x, p.position.y + size * 0.5f + bob, p.position.z};

    rlPushMatrix();
    rlTranslatef(pos.x, pos.y, pos.z);
    rlRotatef(time * 30.0f + p.rotation, 0.0f, 1.0f, 0.0f);
    rlRotatef(time * 20.0f, 1.0f, 0.0f, 0.0f);
    DrawCube({0.0f, 0.0f, 0.0f}, size, size, size, VisualConfig::Road::NeonGlowU2);
    rlPopMatrix();
}
