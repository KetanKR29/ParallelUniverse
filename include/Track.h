#pragma once

#include <vector>
#include "Config.h"
#include "raylib.h"

struct TrackSegment {
    float zStart;
    float zEnd;
};

class Track {
public:
    Track();
    void Reset();
    void Update(float preyZ);
    // Draw the ground plane (CPU distance fade toward sky horizon colour).
    void DrawGround(float cameraZ, Config::Universe u) const;
    // Draw the dark grey road surface + lane dashes + yellow edge lines.
    void DrawRoad(float cameraZ, Config::Universe u) const;
    // Draw lane markings and red/white barriers.
    void DrawBarriers(float cameraZ, Config::Universe u) const;

    // Expose segments so Props can attach scenery to them.
    const std::vector<TrackSegment>& GetSegments() const { return m_segments; }

private:
    std::vector<TrackSegment> m_segments;
    float m_lastPreyZ;

    // Draw a single dark-grey road quad for one segment at Y = 0, tinted by colour.
    void DrawRoadSegment(float zStart, float zEnd, Color colour) const;
};
