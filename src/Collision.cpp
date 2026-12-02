#include "Collision.h"

namespace Collision {
    bool CheckBoxes(const BoundingBox& a, const BoundingBox& b) {
        return CheckCollisionBoxes(a, b);
    }
}
