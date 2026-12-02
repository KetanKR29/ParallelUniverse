#include "FollowLimiter.h"

bool FollowLimiter::Apply(float& preyZ, float& preySpeed, float hunterZ,
                          float hunterSpeed, float dt) {
    m_blocked = false;
    (void)dt;

    if (preySpeed <= 0.0f) return false;

    // Forward is -Z. gap = prey.z - hunter.z is positive when the hunter is
    // ahead of the prey (the normal Universe 2 case) and shrinks as the prey
    // closes in on him.
    float gap = preyZ - hunterZ;

    // ---- Speed easing ----
    // While the prey has plenty of room it keeps full speed. As it closes on
    // the hunter its top speed is reduced, so it settles just behind him
    // instead of slamming into him.
    if (gap < Config::U2_FOLLOW_EASE_ZONE) {
        // 0 at the edge of the ease zone, 1 once the prey reaches the hold gap.
        float t = (Config::U2_FOLLOW_EASE_ZONE - gap) /
                  (Config::U2_FOLLOW_EASE_ZONE - Config::U2_FOLLOW_HOLD_GAP);
        if (t < 0.0f) t = 0.0f;
        if (t > 1.0f) t = 1.0f;

        // Interpolate from the prey's own top speed down to the hunter's speed.
        float maxAllowed = Config::MAX_SPEED +
                           (hunterSpeed - Config::MAX_SPEED) * t;
        if (maxAllowed > Config::MAX_SPEED) maxAllowed = Config::MAX_SPEED;
        if (maxAllowed < Config::MIN_SPEED) maxAllowed = Config::MIN_SPEED;

        if (preySpeed > maxAllowed) {
            preySpeed = maxAllowed;
            m_blocked = true;
        }
    }

    // ---- Hard clamp ----
    // The prey may never overtake the hunter: its Z is pushed back to the
    // minimum gap and its speed is matched to the hunter's so the gap holds
    // steady instead of collapsing.
    float minZ = hunterZ + Config::U2_MIN_FOLLOW_GAP;
    if (preyZ < minZ) {
        preyZ = minZ;
        m_blocked = true;
        if (preySpeed > hunterSpeed) preySpeed = hunterSpeed;
    }

    return m_blocked;
}
