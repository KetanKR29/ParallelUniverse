#include "VisualDraw.h"

#include <cmath>

#include "rlgl.h"

namespace VisualDraw {

void DrawShadedBox(Vector3 position, Vector3 size, Color top, Color side,
                   Color front) {
    const float halfX = size.x * 0.5f;
    const float halfY = size.y * 0.5f;
    const float halfZ = size.z * 0.5f;

    // Top face (brightest)
    DrawCube({position.x, position.y + halfY, position.z}, size.x, 0.02f,
             size.z, top);

    // Side faces (medium) - draw as thin side panels so we keep full depth.
    // Left side (x - halfX)
    DrawCube({position.x - halfX + 0.01f, position.y, position.z}, 0.02f,
             size.y, size.z, side);
    // Right side (x + halfX)
    DrawCube({position.x + halfX - 0.01f, position.y, position.z}, 0.02f,
             size.y, size.z, side);
    // Front side (toward -Z, where the car travels forward)
    DrawCube({position.x, position.y, position.z - halfZ + 0.01f}, size.x,
             size.y, 0.02f, front);
    // Back side (toward +Z)
    DrawCube({position.x, position.y, position.z + halfZ - 0.01f}, size.x,
             size.y, 0.02f, side);

    // Main body box slightly smaller to fill the centre so the shaded faces
    // form a clean outline around a solid core.
    DrawCube(position, size.x - 0.04f, size.y - 0.04f, size.z - 0.04f, top);
}

void DrawBlobShadow(Vector3 center, float radius, unsigned char alpha) {
    // Flat dark translucent circle just above the ground.
    Color shadow = {0, 0, 0, alpha};
    DrawCircle3D({center.x, 0.02f, center.z}, radius, {0.0f, 1.0f, 0.0f}, 0.0f,
                 shadow);
}

} // namespace VisualDraw
