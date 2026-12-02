#pragma once

#include "Config.h"
#include "raylib.h"

// Abstract base class for all in-world entities.
// Provides a common interface for update, draw, and collision bounds.
// Behaviour: Inheritance + Polymorphism + Abstraction.
class GameObject {
public:
    virtual ~GameObject() = default;

    // Update entity state. O(1) per entity.
    virtual void Update(float dt) = 0;

    // Draw entity. O(1) per entity.
    virtual void Draw(Config::Universe u) const = 0;

    // Get axis-aligned bounding box for collision. O(1).
    virtual BoundingBox GetBounds() const = 0;
};
