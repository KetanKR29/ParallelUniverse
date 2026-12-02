#pragma once

#include "Config.h"
#include "raylib.h"

// ---------------------------------------------------------------------------
// VisualDraw: shader-free, CPU-side 3D drawing helpers.
// All drawing uses raylib's default immediate pipeline (DrawCube/DrawCircle3D
// etc.) with hand-picked vertex colours. No textures, no custom shaders, no fog.
// ---------------------------------------------------------------------------
namespace VisualDraw {

// Draw a box with 3 shades so it reads as 3D without lighting:
//   top  = brightest   (sky-facing)
//   side = medium      (side faces)
//   front= darker      (the face turned toward -Z / forward travel)
// `size` is the full width/height/length. The box is centered at `position`.
void DrawShadedBox(Vector3 position, Vector3 size,
                   Color top, Color side, Color front);

// Draw a flat dark translucent blob shadow on the ground (Y fixed to 0.02).
// `radius` is the circle radius, `alpha` the shadow opacity (0..255).
void DrawBlobShadow(Vector3 center, float radius, unsigned char alpha);

} // namespace VisualDraw
