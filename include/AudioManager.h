#pragma once

#include "Config.h"
#include "raylib.h"
#include <string>
#include <unordered_map>

// Procedural audio manager. Generates all sounds in code (no asset files
// required). If audio device init fails, the game still runs silently.
// All game audio goes through this class; no direct raylib audio calls
// elsewhere in the project.
class AudioManager {
public:
    AudioManager();
    ~AudioManager();

    // Initialise the audio device. Safe to call multiple times.
    void Init();

    // Shut down the audio device.
    void Shutdown();

    // Mute / unmute everything.
    void SetMuted(bool muted);
    bool IsMuted() const { return m_muted; }

    // Sound events (call from gameplay systems)
    void PlayEngineLoop();
    void StopEngineLoop();
    void PlayBrakeSqueal();
    void PlayObstacleCrash();
    void PlayProjectileFire();
    void PlayProjectileHit();
    void PlayKeyPickup();
    void PlaySwitchWhoosh();
    void PlayGameOverSting();
    void PlayMenuClick();
    void PlayRoadNoise();  // tire/road rumble, loops while moving
    void StopRoadNoise();

    // Music (procedural looping track per universe)
    void StartMusic(Config::Universe universe);
    void StopMusic();
    void UpdateMusic(float dt);

    // Update engine pitch and road noise based on speed (call every frame while playing)
    void SetEngineSpeed(float speedNormalised);
    void Update(float dt, float preySpeed);

private:
    // Generate a procedural sound from a simple tone + envelope
    Sound GenerateToneSound(float frequency, float durationSec, float volume);

    Sound m_engineLoop;
    Sound m_brakeSqueal;
    Sound m_obstacleCrash;
    Sound m_projectileFire;
    Sound m_projectileHit;
    Sound m_keyPickup;
    Sound m_switchWhoosh;
    Sound m_gameOverSting;
    Sound m_menuClick;
    Sound m_music;
    Sound m_roadNoise;  // tire/road rumble while moving

    bool m_initialised;
    bool m_muted;
    float m_enginePitchTarget;
    float m_enginePitchCurrent;
    float m_musicTimer;
};
