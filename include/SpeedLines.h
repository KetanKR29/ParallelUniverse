#pragma once

#include <vector>
#include "raylib.h"

// Speed lines: screen-space streaks that radiate outward from center to give
// a sense of speed. Purely visual — no gameplay impact.
// Lines spawn near the center and streak toward screen edges; faster speed =
// longer, faster, more opaque lines. Only active above a speed threshold.
class SpeedLines {
public:
    SpeedLines();
    ~SpeedLines() = default;

    // Initialise the line pool (call once after window creation).
    void Init();

    // Update all lines based on current speed (0..MAX_SPEED) and dt.
    // Lines reset to center when they exit the screen.
    void Update(float speed, float dt);

    // Draw all active lines in 2D screen space.
    void Draw() const;

    // Set whether speed lines are enabled (respects quality setting).
    void SetEnabled(bool enabled) { m_enabled = enabled; }
    bool IsEnabled() const { return m_enabled; }

private:
    struct Line {
        Vector2 start;    // line start (screen space)
        Vector2 end;      // line end (screen space)
        float length;     // current length
        float speed;      // pixels per second
        float alpha;      // opacity
        bool active;
    };

    std::vector<Line> m_lines;
    bool m_enabled;
    int m_frameCount;
};
