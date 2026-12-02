#include "Obstacle.h"

#include <cmath>
#include <cstdlib>

#include "rlgl.h"
#include "VisualConfig.h"
#include "VisualDraw.h"

Obstacle::Obstacle() : m_lane(1), m_type(0), m_active(false) {
    m_position = {0.0f, Config::OBSTACLE_SIZE_Y * 0.5f, 0.0f};
}

void Obstacle::Setup(int lane, float z) {
    m_lane = lane;
    m_position.x = Config::LANE_CENTER_X[lane];
    m_position.y = Config::OBSTACLE_SIZE_Y * 0.5f;
    m_position.z = z;
    m_active = true;
    // Seeded random obstacle type based on position for variety.
    unsigned int seed =
        static_cast<unsigned int>(std::abs(m_position.z) * 131u) +
        static_cast<unsigned int>(lane) * 17u;
    seed = seed * 1664525u + 1013904223u;
    m_type = static_cast<int>((seed % 1000u) / 333u); // 0, 1, or 2
    if (m_type > 2) m_type = 2;
}

void Obstacle::Update(float /*dt*/) {
    // Obstacles are stationary; recycling handled by manager
}

BoundingBox Obstacle::GetBounds() const {
    Vector3 halfSize = {
        Config::OBSTACLE_SIZE_X * 0.5f,
        Config::OBSTACLE_SIZE_Y * 0.5f,
        Config::OBSTACLE_SIZE_Z * 0.5f,
    };
    BoundingBox box;
    box.min = {m_position.x - halfSize.x, m_position.y - halfSize.y,
               m_position.z - halfSize.z};
    box.max = {m_position.x + halfSize.x, m_position.y + halfSize.y,
               m_position.z + halfSize.z};
    return box;
}

void Obstacle::Draw(Config::Universe u) const {
    if (!m_active) return;

    // Blob shadow under the obstacle (Y = 0.02, same style as cars)
    VisualDraw::DrawBlobShadow({m_position.x, 0.0f, m_position.z},
                               Config::OBSTACLE_SIZE_X * 0.6f, 110);

    // Pick colour per universe: U1 uses A colour; U2 adds neon tint.
    Color bodyColour = Config::ObstacleColourA(u);
    if (u == Config::Universe::TWO) {
        bodyColour = {static_cast<unsigned char>(std::min(255,
                                 bodyColour.r + 60)),
                      bodyColour.g, bodyColour.b, 255};
    }

    Color top = bodyColour;
    Color side = {static_cast<unsigned char>(bodyColour.r * 0.7f),
                  static_cast<unsigned char>(bodyColour.g * 0.7f),
                  static_cast<unsigned char>(bodyColour.b * 0.7f), 255};
    Color front = {static_cast<unsigned char>(bodyColour.r * 0.5f),
                   static_cast<unsigned char>(bodyColour.g * 0.5f),
                   static_cast<unsigned char>(bodyColour.b * 0.5f), 255};

    float halfX = Config::OBSTACLE_SIZE_X * 0.5f;
    float halfZ = Config::OBSTACLE_SIZE_Z * 0.5f;
    float topY = m_position.y + Config::OBSTACLE_SIZE_Y * 0.5f;
    float rimY = topY + 0.01f;
    Color stripe = Config::ObstacleColourB(u);

    if (m_type == 0) {
        // ---- Traffic barrel: orange cylinder with white stripes ----
        Color barrel = VisualConfig::Obstacle::BarrelOrange;
        Color stripeWhite = VisualConfig::Obstacle::BarrelWhite;
        DrawCylinder({m_position.x, m_position.y, m_position.z},
                     Config::OBSTACLE_SIZE_X * 0.45f,
                     Config::OBSTACLE_SIZE_X * 0.45f,
                     Config::OBSTACLE_SIZE_Y, 16, barrel);
        // White stripes around barrel
        float stripeY1 = m_position.y + Config::OBSTACLE_SIZE_Y * 0.3f;
        float stripeY2 = m_position.y + Config::OBSTACLE_SIZE_Y * 0.7f;
        DrawCylinder({m_position.x, stripeY1, m_position.z},
                     Config::OBSTACLE_SIZE_X * 0.48f,
                     Config::OBSTACLE_SIZE_X * 0.48f, 0.1f, 16, stripeWhite);
        DrawCylinder({m_position.x, stripeY2, m_position.z},
                     Config::OBSTACLE_SIZE_X * 0.48f,
                     Config::OBSTACLE_SIZE_X * 0.48f, 0.1f, 16, stripeWhite);
        // Neon outline for U2
        if (u == Config::Universe::TWO) {
            DrawCylinder({m_position.x, m_position.y, m_position.z},
                         Config::OBSTACLE_SIZE_X * 0.5f,
                         Config::OBSTACLE_SIZE_X * 0.5f,
                         Config::OBSTACLE_SIZE_Y + 0.1f, 16,
                         VisualConfig::Obstacle::NeonOutlineU2);
        }
    } else if (m_type == 1) {
        // ---- Cone: stacked box base plus thin tapered top ----
        VisualDraw::DrawShadedBox(m_position,
                                  {Config::OBSTACLE_SIZE_X * 0.6f,
                                   Config::OBSTACLE_SIZE_Y * 0.5f,
                                   Config::OBSTACLE_SIZE_Z * 0.6f},
                                  top, side, front);
        // Tapered top: thin box getting smaller toward top
        float tipHeight = Config::OBSTACLE_SIZE_Y * 0.6f;
        float tipWidth = Config::OBSTACLE_SIZE_X * 0.3f;
        DrawCube({m_position.x, topY + tipHeight * 0.5f, m_position.z},
                 tipWidth, tipHeight, tipWidth,
                 VisualConfig::Obstacle::ConeTip);
        // Neon outline for U2
        if (u == Config::Universe::TWO) {
            DrawCube({m_position.x, topY + tipHeight * 0.5f, m_position.z},
                     tipWidth + 0.08f, tipHeight + 0.1f, tipWidth + 0.08f,
                     VisualConfig::Obstacle::NeonOutlineU2);
        }
    } else {
        // ---- Barricade: striped red/white bars on two legs ----
        float legY = Config::OBSTACLE_SIZE_Y * 0.25f;
        float legHeight = Config::OBSTACLE_SIZE_Y * 0.5f;
        float legThickness = 0.12f;
        float legZ = Config::OBSTACLE_SIZE_Z * 0.35f;
        // Two legs
        DrawCube({m_position.x - halfX + legThickness, legY, m_position.z - legZ},
                 legThickness, legHeight, legThickness, stripe);
        DrawCube({m_position.x + halfX - legThickness, legY, m_position.z - legZ},
                 legThickness, legHeight, legThickness, stripe);
        DrawCube({m_position.x - halfX + legThickness, legY, m_position.z + legZ},
                 legThickness, legHeight, legThickness, stripe);
        DrawCube({m_position.x + halfX - legThickness, legY, m_position.z + legZ},
                 legThickness, legHeight, legThickness, stripe);
        // Striped horizontal bars
        float barY = legY + legHeight * 0.5f;
        Color bar1 = VisualConfig::Obstacle::BarricadeRed;
        Color bar2 = VisualConfig::Obstacle::BarricadeWhite;
        DrawCube({m_position.x, barY, m_position.z},
                 Config::OBSTACLE_SIZE_X * 0.9f, 0.1f, 0.12f,
                 ((m_type == 2) ? bar1 : bar2));
        DrawCube({m_position.x, barY + 0.12f, m_position.z},
                 Config::OBSTACLE_SIZE_X * 0.9f, 0.1f, 0.12f,
                 ((m_type == 2) ? bar2 : bar1));
        DrawCube({m_position.x, barY + 0.24f, m_position.z},
                 Config::OBSTACLE_SIZE_X * 0.9f, 0.1f, 0.12f,
                 ((m_type == 2) ? bar1 : bar2));
        // Neon outline for U2
        if (u == Config::Universe::TWO) {
            DrawCube({m_position.x, barY, m_position.z},
                     Config::OBSTACLE_SIZE_X * 0.95f, 0.15f, 0.17f,
                     VisualConfig::Obstacle::NeonOutlineU2);
        }
    }
}
