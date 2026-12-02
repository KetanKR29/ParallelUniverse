#include "SpeedLines.h"

#include <cmath>
#include <cstdlib>
#include <ctime>
#include "Config.h"
#include "raylib.h"

SpeedLines::SpeedLines()
    : m_enabled(false), m_frameCount(0) {
    std::srand(static_cast<unsigned int>(std::time(nullptr)));
}

void SpeedLines::Init() {
    m_lines.clear();
    m_lines.reserve(Config::SPEED_LINE_COUNT);
    for (int i = 0; i < Config::SPEED_LINE_COUNT; ++i) {
        Line line;
        line.active = false;
        m_lines.push_back(line);
    }
}

void SpeedLines::Update(float speed, float dt) {
    if (!m_enabled) return;

    // Normalised speed 0..1; lines only appear above a threshold
    float speedNorm = speed / Config::MAX_SPEED;
    if (speedNorm > 1.0f) speedNorm = 1.0f;
    if (speedNorm < Config::SPEED_LINE_MIN_SPEED / Config::MAX_SPEED) {
        // Not fast enough: deactivate all lines
        for (auto& line : m_lines) line.active = false;
        return;
    }

    int screenW = GetScreenWidth();
    int screenH = GetScreenHeight();
    int cx = screenW / 2;
    int cy = screenH / 2;

    // Number of active lines scales with speed
    int targetActive = static_cast<int>(speedNorm * Config::SPEED_LINE_COUNT);
    if (targetActive > Config::SPEED_LINE_COUNT) targetActive = Config::SPEED_LINE_COUNT;

    // Activate lines as needed
    int activeCount = 0;
    for (auto& line : m_lines) {
        if (line.active) {
            activeCount++;
            continue;
        }
        if (activeCount < targetActive) {
            // Spawn a new line at center, pointing to a random edge direction
            float angle = static_cast<float>(std::rand()) / RAND_MAX * 6.283185f;
            float dirX = std::cosf(angle);
            float dirY = std::sinf(angle);

            // Max possible length to screen edge from center in this direction
            float maxLenX = (dirX > 0) ? (screenW - cx) : cx;
            float maxLenY = (dirY > 0) ? (screenH - cy) : cy;
            float maxLen = (std::fabsf(dirX) > std::fabsf(dirY))
                ? (maxLenX / std::fabsf(dirX))
                : (maxLenY / std::fabsf(dirY));

            line.start = {static_cast<float>(cx), static_cast<float>(cy)};
            line.end = {static_cast<float>(cx) + dirX * maxLen,
                        static_cast<float>(cy) + dirY * maxLen};
            line.length = 0.0f;
            // Faster speed = faster streaks
            line.speed = 400.0f + speedNorm * 800.0f;
            line.alpha = 120.0f + speedNorm * 135.0f;
            line.active = true;
            activeCount++;
        }
    }

    // Advance active lines outward
    for (auto& line : m_lines) {
        if (!line.active) continue;
        line.length += line.speed * dt;
        if (line.length > 900.0f) {  // long enough to exit screen
            line.active = false;
        }
    }

    m_frameCount++;
}

void SpeedLines::Draw() const {
    if (!m_enabled) return;

    int cx = GetScreenWidth() / 2;
    int cy = GetScreenHeight() / 2;

    for (const auto& line : m_lines) {
        if (!line.active) continue;

        // Direction from center to line end
        float dx = line.end.x - cx;
        float dy = line.end.y - cy;
        float dist = std::sqrtf(dx * dx + dy * dy);
        if (dist <= 0.0f) continue;
        float ux = dx / dist;
        float uy = dy / dist;

        // Line segment: from (length - lineLen) to length along the ray
        float lineLen = 60.0f + line.length * 0.1f;  // longer streak at speed
        if (lineLen > line.length) lineLen = line.length;
        float startLen = line.length - lineLen;
        if (startLen < 0.0f) startLen = 0.0f;

        Vector2 p1 = {cx + ux * startLen, cy + uy * startLen};
        Vector2 p2 = {cx + ux * line.length, cy + uy * line.length};

        unsigned char alpha =
            static_cast<unsigned char>(line.alpha *
                                       (startLen > 0.0f ? 1.0f : line.length / 100.0f));
        if (alpha > 255) alpha = 255;

        DrawLineEx(p1, p2, 2.0f, {255, 255, 255, alpha});
    }
}
