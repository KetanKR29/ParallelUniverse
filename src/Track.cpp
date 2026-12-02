#include "Track.h"

#include <algorithm>
#include <cmath>

#include "VisualConfig.h"
#include "rlgl.h"

namespace {

// Ground is drawn in segments so the U2 neon grid can be drawn per-segment.
constexpr float GroundSegmentSize = 20.0f;

} // namespace

Track::Track() : m_lastPreyZ(0.0f) {
    Reset();
}

void Track::Reset() {
    m_segments.clear();
    m_lastPreyZ = 0.0f;
    const int segmentCount = 60;
    const float segmentLength = Config::ROAD_LENGTH / static_cast<float>(segmentCount);
    for (int i = 0; i < segmentCount; ++i) {
        TrackSegment seg;
        seg.zStart = Config::ROAD_START_Z - i * segmentLength;
        seg.zEnd = seg.zStart - segmentLength;
        m_segments.push_back(seg);
    }
}

void Track::Update(float preyZ) {
    m_lastPreyZ = preyZ;
    const float behindThreshold = preyZ + 30.0f;

    // Find segments fully behind the prey
    std::vector<int> behindIndices;
    for (int i = 0; i < static_cast<int>(m_segments.size()); ++i) {
        if (m_segments[i].zStart > behindThreshold) {
            behindIndices.push_back(i);
        }
    }

    // Sort furthest behind first (highest zStart)
    std::sort(behindIndices.begin(), behindIndices.end(),
              [this](int a, int b) { return m_segments[a].zStart > m_segments[b].zStart; });

    for (int idx : behindIndices) {
        float segmentLength = m_segments[idx].zStart - m_segments[idx].zEnd;

        // Find current frontmost (lowest zEnd)
        float minZEnd = m_segments[0].zEnd;
        for (const auto& seg : m_segments) {
            if (seg.zEnd < minZEnd) minZEnd = seg.zEnd;
        }

        m_segments[idx].zStart = minZEnd;
        m_segments[idx].zEnd = minZEnd - segmentLength;
    }
}

// Draw a single dark-grey road quad for one segment at Y = 0.
void Track::DrawRoadSegment(float zStart, float zEnd, Color colour) const {
    const float halfW = Config::ROAD_WIDTH * 0.5f;
    const float y = 0.0f;

    rlBegin(RL_QUADS);
    rlNormal3f(0.0f, 1.0f, 0.0f);

    rlColor4ub(colour.r, colour.g, colour.b, colour.a);
    rlVertex3f(-halfW, y, zStart);
    rlColor4ub(colour.r, colour.g, colour.b, colour.a);
    rlVertex3f(halfW, y, zStart);
    rlColor4ub(colour.r, colour.g, colour.b, colour.a);
    rlVertex3f(halfW, y, zEnd);
    rlColor4ub(colour.r, colour.g, colour.b, colour.a);
    rlVertex3f(-halfW, y, zEnd);

    rlEnd();
}

void Track::DrawGround(float cameraZ, Config::Universe u) const {
    // Ground plane follows the prey in Z, slightly below the road.
    // Drawn with natural texture colour at all distances (no horizon-colour
    // fade that would read as fog covering the road).
    const float groundY = -0.05f;
    const float groundSize = 500.0f;

    // Base ground colour per universe.
    Color baseColour =
        (u == Config::Universe::TWO) ? VisualConfig::Road::GrassU2
                                     : VisualConfig::Road::GrassU1;

    const float half = groundSize * 0.5f;
    const float zFront = cameraZ + groundSize * 0.5f;  // far edge ahead
    const float zBack = cameraZ - groundSize * 0.5f;   // near edge behind

    // Draw ground in strips along Z, all at natural base colour.
    const float stripDepth = GroundSegmentSize;
    for (float z = zBack; z < zFront; z += stripDepth) {
        float zSegStart = z;
        float zSegEnd = z + stripDepth;

        float segHalf = groundSize * 0.5f;
        rlBegin(RL_QUADS);
        rlNormal3f(0.0f, 1.0f, 0.0f);

        rlColor4ub(baseColour.r, baseColour.g, baseColour.b, baseColour.a);
        rlVertex3f(-segHalf, groundY, zSegStart);
        rlColor4ub(baseColour.r, baseColour.g, baseColour.b, baseColour.a);
        rlVertex3f(segHalf, groundY, zSegStart);
        rlColor4ub(baseColour.r, baseColour.g, baseColour.b, baseColour.a);
        rlVertex3f(segHalf, groundY, zSegEnd);
        rlColor4ub(baseColour.r, baseColour.g, baseColour.b, baseColour.a);
        rlVertex3f(-segHalf, groundY, zSegEnd);

        rlEnd();

        // U1 ground grid: subtle dashed lines along Z (no cross-grid, low alpha)
        if (u == Config::Universe::ONE) {
            const float gridY = groundY + 0.01f;  // flush with ground surface
            const float gridThickness = 0.02f;    // thin, line-like
            Color gridColour = {180, 180, 180, 90}; // faint grey-white
            // Lines along Z at road edges and lane dividers
            float gridXs[4] = {-6.0f, -2.0f, 2.0f, 6.0f};
            for (float gx : gridXs) {
                DrawCube({gx, gridY, zSegStart}, gridThickness, 0.04f,
                         stripDepth, gridColour);
            }
        }

        // U2 neon grid lines: thin brighter boxes every 10 units, along X and Z.
        if (u == Config::Universe::TWO) {
            const float gridY = groundY + 0.03f;
            const float gridThickness = 0.06f;
            Color gridColour = {180, 120, 255, 255};  // bright neon
            // Lines along Z (varying X)
            for (float gx = -segHalf; gx <= segHalf; gx += 10.0f) {
                DrawCube({gx, gridY, z}, gridThickness, 0.04f,
                         stripDepth, gridColour);
            }
            // Lines along X (varying Z)
            for (float gz = zSegStart; gz <= zSegEnd; gz += 10.0f) {
                DrawCube({0.0f, gridY, gz}, groundSize, 0.04f, gridThickness,
                         gridColour);
            }
        }
    }
}

void Track::DrawRoad(float cameraZ, Config::Universe u) const {
    // Base road colour per universe (dark grey / dark purple).
    Color baseColour =
        (u == Config::Universe::TWO) ? VisualConfig::Road::RoadSurfaceU2
                                     : VisualConfig::Road::RoadSurfaceU1;

    // Draw the road surface segment by segment at natural base colour
    // (no horizon-colour fade that would read as fog covering the road).
    for (const auto& seg : m_segments) {
        DrawRoadSegment(seg.zStart, seg.zEnd, baseColour);
    }

    // Lane dashes: white dashed lines, continuous across recycled segments.
    // Drawn as thin flat boxes at Y = 0.01, aligned on global Z so dashes
    // stay continuous regardless of segment recycling.
    const float dashY = 0.01f;
    const float dashLength = 6.0f;
    const float dashGap = 4.0f;
    const float dashStep = dashLength + dashGap;
    const float dashZ = 0.35f;  // thickness along Z
    const int laneCount = Config::LANE_COUNT;

    // True backmost segment edge (lowest zEnd), not just m_segments.back()
    // which depends on vector order after in-place recycling. Without this,
    // dashes disappear ahead of the car once recycled segments extend past
    // m_segments.back().zEnd, then reappear only when that segment is
    // recycled again.
    float minZ = cameraZ - 300.0f;
    for (const auto& seg : m_segments) {
        if (seg.zEnd < minZ) minZ = seg.zEnd;
    }

    for (int lane = 0; lane < laneCount - 1; ++lane) {
        float dividerX = Config::DIVIDER_X[lane];
        // Global alignment: start from ROAD_START_Z and step backwards.
        float zCursor = Config::ROAD_START_Z;
        while (zCursor > minZ) {
            float dashStart = zCursor;
            float dashEnd = zCursor - dashLength;
            // Only draw if this dash overlaps any visible segment range.
            bool visible = false;
            for (const auto& seg : m_segments) {
                if (dashEnd <= seg.zStart && dashStart >= seg.zEnd) {
                    visible = true;
                    break;
                }
            }
            if (visible) {
                DrawCube({dividerX, dashY, (dashStart + dashEnd) * 0.5f},
                         0.2f, 0.05f, dashLength,
                         (u == Config::Universe::TWO)
                             ? VisualConfig::Road::LaneDividerU2
                             : VisualConfig::Road::LaneDividerU1);
            }
            zCursor -= dashStep;
        }
    }

    // Yellow edge lines: solid thin boxes at Y = 0.02, along both road edges.
    const float edgeY = 0.02f;
    const float edgeThickness = 0.3f;
    for (float edgeX : Config::EDGE_LINE_X) {
        for (const auto& seg : m_segments) {
            float midZ = (seg.zStart + seg.zEnd) * 0.5f;
            float length = seg.zStart - seg.zEnd;
            DrawCube({edgeX, edgeY, midZ}, edgeThickness, 0.05f, length,
                     VisualConfig::Road::EdgeLineU2);
        }
    }
}

void Track::DrawBarriers(float cameraZ, Config::Universe u) const {
    const float barrierY = Config::BARRIER_HEIGHT * 0.5f;
    const float blockLength = Config::BARRIER_BLOCK_LENGTH;
    const float blockWidth = Config::BARRIER_BLOCK_WIDTH;
    const float stripThickness = 0.08f;

    // Reflective strip colour (bright silver).
    Color stripColour = {230, 230, 240, 255};

    // Draw range.
    float zFront = cameraZ + 40.0f;
    float zBack = cameraZ - 260.0f;

    for (const auto& seg : m_segments) {
        if (seg.zEnd > zFront || seg.zStart < zBack) continue;

        int biStart =
            static_cast<int>(std::ceil((Config::ROAD_START_Z - seg.zStart) / blockLength));
        int biEnd =
            static_cast<int>(std::floor((Config::ROAD_START_Z - seg.zEnd) / blockLength));
        for (int i = biStart; i <= biEnd; ++i) {
            float zStart = Config::ROAD_START_Z - i * blockLength;
            float zEnd = zStart - blockLength;
            if (zEnd < seg.zEnd || zStart > seg.zStart) continue;
            float zMid = (zStart + zEnd) * 0.5f;
            Color red = Config::BarrierRed(u);
            Color white = Config::BarrierWhite(u);
            Color blockColour = (i % 2 == 0) ? red : white;

            // Brighter top face: lerp toward white.
            Color topColour = blockColour;
            topColour.r = static_cast<unsigned char>(
                std::min(255, static_cast<int>(blockColour.r) + 40));
            topColour.g = static_cast<unsigned char>(
                std::min(255, static_cast<int>(blockColour.g) + 40));
            topColour.b = static_cast<unsigned char>(
                std::min(255, static_cast<int>(blockColour.b) + 40));

            for (float barrierX : Config::BARRIER_X) {
                // Main block.
                DrawCube({barrierX, barrierY, zMid}, blockWidth,
                         Config::BARRIER_HEIGHT, blockLength, blockColour);

                // Brighter top face (thin slab on top).
                float topY = barrierY + Config::BARRIER_HEIGHT * 0.5f + 0.01f;
                DrawCube({barrierX, topY, zMid}, blockWidth, 0.04f,
                         blockLength, topColour);

                // Reflective strip along the outer side of the barrier.
                float stripX = barrierX +
                               (barrierX > 0.0f ? blockWidth * 0.5f
                                                : -blockWidth * 0.5f);
                DrawCube({stripX, barrierY, zMid}, stripThickness,
                         Config::BARRIER_HEIGHT * 0.9f, blockLength,
                         stripColour);
            }
        }
    }
}
