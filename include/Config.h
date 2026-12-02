#pragma once

#include "raylib.h"

namespace Config {

enum class Universe { ONE, TWO };

enum class GameState { MAIN_MENU, PLAYING, PAUSED, GAME_OVER, HOW_TO_PLAY };

// World
constexpr float ROAD_WIDTH = 12.0f;
constexpr float ROAD_LENGTH = 300.0f;
constexpr float ROAD_START_Z = 20.0f;
constexpr float ROAD_END_Z = -280.0f;
constexpr float ROAD_Y = 0.0f;
constexpr float ROAD_THICKNESS = 0.1f;

// Forward is -Z. Lanes run along Z.
constexpr int LANE_COUNT = 3;
constexpr float LANE_WIDTH = 4.0f;
constexpr float LANE_CENTER_X[LANE_COUNT] = {-4.0f, 0.0f, 4.0f};

// Lane markings
constexpr float DIVIDER_X[2] = {-2.0f, 2.0f};
constexpr float EDGE_LINE_X[2] = {-6.0f, 6.0f};

// Barriers
constexpr float BARRIER_X[2] = {-6.5f, 6.5f};
constexpr float BARRIER_HEIGHT = 1.0f;
constexpr float BARRIER_BLOCK_LENGTH = 4.0f;
constexpr float BARRIER_BLOCK_WIDTH = 0.5f;

// Colours
constexpr Color ROAD_COLOUR = {60, 60, 60, 255};
constexpr Color DIVIDER_COLOUR = {255, 255, 255, 255};
constexpr Color EDGE_LINE_COLOUR = {255, 255, 0, 255};
constexpr Color BARRIER_RED = {200, 0, 0, 255};
constexpr Color BARRIER_WHITE = {255, 255, 255, 255};
constexpr Color GROUND_COLOUR = {60, 160, 60, 255};
constexpr Color SKY_COLOUR = {135, 206, 235, 255};
constexpr Color PREY_COLOUR = {0, 120, 255, 255};
constexpr Color HUNTER_COLOUR = {255, 60, 60, 255};
constexpr Color CABIN_COLOUR = {220, 220, 220, 255};

// Car
constexpr float CAR_WIDTH = 2.0f;
constexpr float CAR_HEIGHT = 1.0f;
constexpr float CAR_LENGTH = 4.0f;

// Speed
constexpr float MAX_SPEED = 40.0f;
constexpr float MIN_SPEED = 0.0f;
constexpr float ACCELERATION = 15.0f;
constexpr float BRAKE_DECEL = 30.0f;
constexpr float DRAG_DECEL = 5.0f;

// Lane change
constexpr float LANE_CHANGE_SPEED = 16.0f;
constexpr float LANE_CHANGE_EPSILON = 0.01f;

// Visual tilt
constexpr float MAX_YAW_DEG = 12.0f;
constexpr float MAX_ROLL_DEG = 4.0f;
constexpr float MAX_PITCH_DEG = 3.0f;

// Camera
constexpr float CAMERA_OFFSET_Y = 5.0f;
constexpr float CAMERA_OFFSET_Z = 12.0f;
constexpr float CAMERA_LOOK_AHEAD_Z = -8.0f;
constexpr float BASE_FOV = 60.0f;
constexpr float MAX_FOV = 72.0f;
constexpr float CAMERA_LERP_SPEED = 6.0f;

// Universe 2
constexpr float U2_HUNTER_LEAD = 40.0f;
constexpr float U2_HUNTER_SPEED = Config::MAX_SPEED;
constexpr float U2_HUNTER_SPEED_VARIATION = 3.0f;
// Hunter runs slightly slower than the prey so the player slowly closes in.
constexpr float U2_HUNTER_SPEED_BIAS = -1.5f;
// Pull factor used to drag the hunter back when he drifts too far ahead.
constexpr float U2_GAP_SPEED_GAIN = 0.6f;
constexpr float U2_HUNTER_ACCEL = 14.0f;
constexpr float U2_REACTION_DELAY = 0.4f;
constexpr float U2_LANE_SPEED = 12.0f;
constexpr float U2_LANE_COOLDOWN = 0.9f;
constexpr float U2_MISTAKE_CHANCE = 0.2f;

// Universe 2 follow limiter
// Absolute limit: the prey may never get closer than this to the hunter.
constexpr float U2_MIN_FOLLOW_GAP = 8.0f;
// The prey settles at this gap behind the hunter (speeds are matched here).
constexpr float U2_FOLLOW_HOLD_GAP = 18.0f;
// Above this gap the prey has full freedom of speed.
constexpr float U2_FOLLOW_EASE_ZONE = 30.0f;

// Universe 2 weapon (continuous fire, replaces FIRE_COOLDOWN in U2)
constexpr float U2_FIRE_INTERVAL = 0.7f;
constexpr float U2_FIRE_INTERVAL_MIN = 0.4f;
constexpr float U2_DIFFICULTY_RAMP = 0.01f;
constexpr int U2_BURST_SIZE = 3;
constexpr float U2_BURST_PAUSE = 1.2f;
constexpr float U2_TELEGRAPH_TIME = 0.1f;

// Weapon
constexpr float FIRE_COOLDOWN = 1.6f;
constexpr float FIRE_TELEGRAPH = 0.35f;
constexpr float PROJECTILE_SPEED = 150.0f;
constexpr float PROJECTILE_SIZE_X = 0.6f;
constexpr float PROJECTILE_SIZE_Y = 0.6f;
constexpr float PROJECTILE_SIZE_Z = 1.2f;
constexpr float PROJECTILE_LIFETIME = 3.0f;
constexpr float FIRE_RANGE_MAX = 60.0f;

// Prey health
constexpr int PREY_MAX_HP = 3;
constexpr int PROJECTILE_DAMAGE = 1;
constexpr float PROJECTILE_SPEED_FACTOR = 0.6f;

// Key pickup & universe switching
constexpr float KEY_FIRST_SPAWN_DISTANCE = 300.0f;
constexpr float KEY_SPAWN_AHEAD = 120.0f;
constexpr float KEY_RESPAWN_DISTANCE = 250.0f;
constexpr float KEY_PICKUP_RADIUS = 2.0f;
constexpr float KEY_BOB_HEIGHT = 0.3f;
constexpr float KEY_SPIN_SPEED = 120.0f;
constexpr float KEY_HOVER_Y = 1.5f;

// Portals (drive-through universe switch after key collected)
constexpr float PORTAL_SPAWN_MIN_DISTANCE = 200.0f;  // min metres after key
constexpr float PORTAL_SPAWN_MAX_DISTANCE = 300.0f;  // max metres after key
constexpr float PORTAL_SPAWN_AHEAD = 150.0f;         // metres ahead of prey
constexpr float PORTAL_TRIGGER_RADIUS = 2.5f;        // drive-through radius
constexpr float PORTAL_HOVER_Y = 1.5f;
constexpr float PORTAL_SPIN_SPEED = 90.0f;
constexpr int PORTAL_CLEAR_RADIUS = 8;               // clear obstacles around portal

constexpr float SWITCH_COOLDOWN = 3.0f;
constexpr float SWITCH_TRANSITION_TIME = 0.6f;
constexpr float SWITCH_INVULN_TIME = 1.5f;

constexpr bool DEBUG_FREE_SWITCH = false;

// Audio
constexpr float MASTER_VOLUME = 0.7f;
constexpr float MUSIC_VOLUME = 0.4f;
constexpr float SFX_VOLUME = 0.8f;

// UI
constexpr float MENU_FADE_TIME = 0.4f;
constexpr float BANNER_TIME = 2.0f;
constexpr float SCREEN_SHAKE_TIME = 0.25f;
constexpr float SCREEN_SHAKE_STRENGTH = 0.4f;

// Countdown before a new run starts (3, 2, 1, GO)
constexpr float COUNTDOWN_DURATION = 3.0f;

// Effects
constexpr float ENGINE_PITCH_MIN = 0.8f;
constexpr float ENGINE_PITCH_MAX = 1.8f;
constexpr int SPEED_LINE_COUNT = 40;
constexpr float SPEED_LINE_MIN_SPEED = 25.0f;
constexpr int PARTICLE_MAX = 300;

// Hunter (Universe 1)
constexpr float HUNTER_MAX_SPEED = Config::MAX_SPEED;
constexpr float HUNTER_ACCEL = 14.0f;
constexpr float HUNTER_LANE_SPEED = 12.0f;
constexpr float HUNTER_REACTION_DELAY = 0.35f;
constexpr float HUNTER_LANE_COOLDOWN = 0.8f;
constexpr float HUNTER_START_GAP = 15.0f;
constexpr float CATCH_DISTANCE = 4.0f;

// Obstacles
constexpr float OBSTACLE_SPAWN_AHEAD = 150.0f;
constexpr float OBSTACLE_MIN_SPACING = 25.0f;
constexpr float OBSTACLE_MAX_SPACING = 45.0f;
constexpr float OBSTACLE_DESPAWN_BEHIND = 30.0f;
// Difficulty ramp: spacing shrinks toward MIN over the first N seconds
constexpr float OBSTACLE_RAMP_TIME = 60.0f;   // seconds to reach max difficulty
constexpr float OBSTACLE_RAMP_MAX_REDUCTION = 15.0f; // max spacing reduction
constexpr float OBSTACLE_SIZE_X = 2.5f;
constexpr float OBSTACLE_SIZE_Y = 1.5f;
constexpr float OBSTACLE_SIZE_Z = 2.5f;
constexpr float OBSTACLE_HIT_SPEED_FACTOR = 0.4f;
constexpr float HIT_INVULN_TIME = 1.0f;
constexpr float HIT_SLOW_RECOVERY = 0.5f;
constexpr float OBSTACLE_AVOID_DIST = 15.0f;

// Colours
constexpr Color OBSTACLE_COLOUR_A = {255, 140, 0, 255};
constexpr Color OBSTACLE_COLOUR_B = {0, 0, 0, 255};
constexpr Color CAUGHT_COLOUR = {255, 0, 0, 255};

// Universe 2 visual theme (opposite / parallel dimension)
constexpr Color U2_SKY_COLOUR = {60, 0, 60, 255};
constexpr Color U2_ROAD_COLOUR = {40, 0, 40, 255};
constexpr Color U2_GROUND_COLOUR = {120, 0, 0, 255};
constexpr Color U2_DIVIDER_COLOUR = {255, 0, 255, 255};
constexpr Color U2_EDGE_LINE_COLOUR = {255, 255, 0, 255};
constexpr Color U2_BARRIER_RED = {255, 100, 100, 255};
constexpr Color U2_BARRIER_WHITE = {255, 255, 255, 255};
constexpr Color U2_PREY_COLOUR = {255, 0, 255, 255};
constexpr Color U2_HUNTER_COLOUR = {0, 255, 255, 255};
constexpr Color U2_CABIN_COLOUR = {255, 255, 255, 255};

// Colour selectors by universe (parallel / opposite dimension theme)
inline constexpr Color SkyColour(Universe u) {
    return (u == Universe::TWO) ? U2_SKY_COLOUR : SKY_COLOUR;
}
inline constexpr Color RoadColour(Universe u) {
    return (u == Universe::TWO) ? U2_ROAD_COLOUR : ROAD_COLOUR;
}
inline constexpr Color GroundColour(Universe u) {
    return (u == Universe::TWO) ? U2_GROUND_COLOUR : GROUND_COLOUR;
}
inline constexpr Color DividerColour(Universe u) {
    return (u == Universe::TWO) ? U2_DIVIDER_COLOUR : DIVIDER_COLOUR;
}
inline constexpr Color EdgeLineColour(Universe u) {
    return (u == Universe::TWO) ? U2_EDGE_LINE_COLOUR : EDGE_LINE_COLOUR;
}
inline constexpr Color BarrierRed(Universe u) {
    return (u == Universe::TWO) ? U2_BARRIER_RED : BARRIER_RED;
}
inline constexpr Color BarrierWhite(Universe u) {
    return (u == Universe::TWO) ? U2_BARRIER_WHITE : BARRIER_WHITE;
}
inline constexpr Color PreyColour(Universe u) {
    return (u == Universe::TWO) ? U2_PREY_COLOUR : PREY_COLOUR;
}
inline constexpr Color HunterColour(Universe u) {
    return (u == Universe::TWO) ? U2_HUNTER_COLOUR : HUNTER_COLOUR;
}
inline constexpr Color CabinColour(Universe u) {
    return (u == Universe::TWO) ? U2_CABIN_COLOUR : CABIN_COLOUR;
}
inline constexpr Color ObstacleColourA(Universe u) {
    return (u == Universe::TWO) ? U2_HUNTER_COLOUR : OBSTACLE_COLOUR_A;
}
inline constexpr Color ObstacleColourB(Universe u) {
    return (u == Universe::TWO) ? U2_CABIN_COLOUR : OBSTACLE_COLOUR_B;
}
inline constexpr Color CaughtColour(Universe u) {
    return (u == Universe::TWO) ? U2_PREY_COLOUR : CAUGHT_COLOUR;
}

// Window
constexpr int WINDOW_WIDTH = 1280;
constexpr int WINDOW_HEIGHT = 720;
constexpr int TARGET_FPS = 60;
constexpr char WINDOW_TITLE[] = "Parallel Universe Escape";

} // namespace Config
