#include "AudioManager.h"

#include <cmath>
#include <cstdlib>
#include <ctime>

AudioManager::AudioManager()
    : m_engineLoop{0},
      m_brakeSqueal{0},
      m_obstacleCrash{0},
      m_projectileFire{0},
      m_projectileHit{0},
      m_keyPickup{0},
      m_switchWhoosh{0},
      m_gameOverSting{0},
      m_menuClick{0},
      m_music{0},
      m_roadNoise{0},
      m_initialised(false),
      m_muted(false),
      m_enginePitchTarget(1.0f),
      m_enginePitchCurrent(1.0f),
      m_musicTimer(0.0f) {
    std::srand(static_cast<unsigned int>(std::time(nullptr)));
}

AudioManager::~AudioManager() {
    Shutdown();
}

void AudioManager::Init() {
    if (m_initialised) return;
    // Try to init audio; if it fails we just run silently.
    InitAudioDevice();
    m_initialised = IsAudioDeviceReady();
    if (!m_initialised) return;

    SetMasterVolume(Config::MASTER_VOLUME);

    // ---- Procedural sound effects ----
    // Engine loop: low sine drone
    m_engineLoop = GenerateToneSound(110.0f, 1.0f, 0.3f);

    // Road noise: engine rumble + tire noise that gets louder with speed
    m_roadNoise = GenerateToneSound(150.0f, 2.0f, 0.4f);

    // Brake squeal: high noise burst
    m_brakeSqueal = GenerateToneSound(2000.0f, 0.5f, 0.5f);

    // Obstacle crash: low square burst + noise
    m_obstacleCrash = GenerateToneSound(150.0f, 0.6f, 0.7f);

    // Projectile fire: quick rising sine
    m_projectileFire = GenerateToneSound(400.0f, 0.15f, 0.5f);

    // Projectile hit: short square thump
    m_projectileHit = GenerateToneSound(300.0f, 0.2f, 0.6f);

    // Key pickup chime: arpeggio-like sine
    m_keyPickup = GenerateToneSound(880.0f, 0.4f, 0.6f);

    // Switch whoosh: noise sweep (sine low-pass feel)
    m_switchWhoosh = GenerateToneSound(300.0f, 0.7f, 0.5f);

    // Game over sting: descending sine
    m_gameOverSting = GenerateToneSound(440.0f, 1.0f, 0.7f);

    // Menu click: short beep
    m_menuClick = GenerateToneSound(1200.0f, 0.08f, 0.4f);

    // Music: generate a low drone per universe handled in StartMusic
}

void AudioManager::Shutdown() {
    if (!m_initialised) return;
    StopMusic();
    UnloadSound(m_engineLoop);
    UnloadSound(m_brakeSqueal);
    UnloadSound(m_obstacleCrash);
    UnloadSound(m_projectileFire);
    UnloadSound(m_projectileHit);
    UnloadSound(m_keyPickup);
    UnloadSound(m_switchWhoosh);
    UnloadSound(m_gameOverSting);
    UnloadSound(m_menuClick);
    UnloadSound(m_music);
    UnloadSound(m_roadNoise);
    CloseAudioDevice();
    m_initialised = false;
}

void AudioManager::SetMuted(bool muted) {
    m_muted = muted;
}

Sound AudioManager::GenerateToneSound(float frequency, float durationSec,
                                      float volume) {
    if (!m_initialised) return Sound{0};

    const int sampleRate = 44100;
    const int frameCount = static_cast<int>(sampleRate * durationSec);
    const int dataSize = frameCount * sizeof(short);
    short* data = static_cast<short*>(std::malloc(dataSize));
    if (!data) return Sound{0};

    const float twoPi = 6.283185307f;
    const float phaseInc = twoPi * frequency / static_cast<float>(sampleRate);
    float phase = 0.0f;
    const float attack = 0.05f;
    const float decay = durationSec * 0.3f;

    for (int i = 0; i < frameCount; ++i) {
        float t = static_cast<float>(i) / static_cast<float>(sampleRate);
        // Envelope: quick attack, exponential decay
        float env = 1.0f;
        if (t < attack) env = t / attack;
        else if (t > durationSec - decay)
            env = (durationSec - t) / decay;
        float sample = std::sinf(phase) * env * volume * 0.5f;
        // Clamp to short range
        short s = static_cast<short>(sample * 16000.0f);
        data[i] = s;
        phase += phaseInc;
        if (phase > twoPi) phase -= twoPi;
    }

    Wave wave{};
    wave.frameCount = frameCount;
    wave.sampleRate = sampleRate;
    wave.sampleSize = 16;
    wave.channels = 1;
    wave.data = data;

    Sound sound = LoadSoundFromWave(wave);
    UnloadWave(wave);
    return sound;
}

void AudioManager::SetEngineSpeed(float speedNormalised) {
    if (!m_initialised) return;
    float pitch = Config::ENGINE_PITCH_MIN +
                  speedNormalised *
                      (Config::ENGINE_PITCH_MAX - Config::ENGINE_PITCH_MIN);
    if (pitch < Config::ENGINE_PITCH_MIN) pitch = Config::ENGINE_PITCH_MIN;
    if (pitch > Config::ENGINE_PITCH_MAX) pitch = Config::ENGINE_PITCH_MAX;
    m_enginePitchTarget = pitch;
}

void AudioManager::Update(float dt, float preySpeed) {
    if (!m_initialised) return;

    // Engine pitch follows speed
    m_enginePitchCurrent += (m_enginePitchTarget - m_enginePitchCurrent) * dt * 5.0f;
    if (m_enginePitchCurrent < Config::ENGINE_PITCH_MIN)
        m_enginePitchCurrent = Config::ENGINE_PITCH_MIN;
    if (m_enginePitchCurrent > Config::ENGINE_PITCH_MAX)
        m_enginePitchCurrent = Config::ENGINE_PITCH_MAX;

    SetSoundPitch(m_engineLoop, m_enginePitchCurrent);
    SetSoundVolume(m_engineLoop, m_muted ? 0.0f : Config::SFX_VOLUME * 0.25f);

    // Road noise: louder as speed increases
    if (preySpeed > 5.0f) {
        float noiseVol = Config::SFX_VOLUME * 0.25f * (preySpeed / Config::MAX_SPEED);
        if (noiseVol > Config::SFX_VOLUME * 0.6f)
            noiseVol = Config::SFX_VOLUME * 0.6f;
        SetSoundVolume(m_roadNoise, m_muted ? 0.0f : noiseVol);
        PlayRoadNoise();
    } else {
        StopRoadNoise();
    }

    UpdateMusic(dt);
}

void AudioManager::PlayEngineLoop() {
    if (!m_initialised || m_muted) return;
    if (!IsSoundPlaying(m_engineLoop)) PlaySound(m_engineLoop);
}

void AudioManager::StopEngineLoop() {
    if (!m_initialised) return;
    StopSound(m_engineLoop);
}

void AudioManager::PlayBrakeSqueal() {
    if (!m_initialised || m_muted) return;
    SetSoundVolume(m_brakeSqueal, Config::SFX_VOLUME);
    PlaySound(m_brakeSqueal);
}

void AudioManager::PlayObstacleCrash() {
    if (!m_initialised || m_muted) return;
    SetSoundVolume(m_obstacleCrash, Config::SFX_VOLUME);
    PlaySound(m_obstacleCrash);
}

void AudioManager::PlayProjectileFire() {
    if (!m_initialised || m_muted) return;
    SetSoundVolume(m_projectileFire, Config::SFX_VOLUME);
    PlaySound(m_projectileFire);
}

void AudioManager::PlayProjectileHit() {
    if (!m_initialised || m_muted) return;
    SetSoundVolume(m_projectileHit, Config::SFX_VOLUME);
    PlaySound(m_projectileHit);
}

void AudioManager::PlayKeyPickup() {
    if (!m_initialised || m_muted) return;
    SetSoundVolume(m_keyPickup, Config::SFX_VOLUME);
    PlaySound(m_keyPickup);
}

void AudioManager::PlaySwitchWhoosh() {
    if (!m_initialised || m_muted) return;
    SetSoundVolume(m_switchWhoosh, Config::SFX_VOLUME);
    PlaySound(m_switchWhoosh);
}

void AudioManager::PlayGameOverSting() {
    if (!m_initialised || m_muted) return;
    SetSoundVolume(m_gameOverSting, Config::SFX_VOLUME);
    PlaySound(m_gameOverSting);
}

void AudioManager::PlayMenuClick() {
    if (!m_initialised || m_muted) return;
    SetSoundVolume(m_menuClick, Config::SFX_VOLUME);
    PlaySound(m_menuClick);
}

void AudioManager::PlayRoadNoise() {
    if (!m_initialised || m_muted) return;
    if (!IsSoundPlaying(m_roadNoise)) PlaySound(m_roadNoise);
}

void AudioManager::StopRoadNoise() {
    if (!m_initialised) return;
    StopSound(m_roadNoise);
}

void AudioManager::StartMusic(Config::Universe universe) {
    if (!m_initialised || m_muted) return;
    StopMusic();
    // Procedural drone music: low sine at different base freq per universe
    float baseFreq = (universe == Config::Universe::TWO) ? 110.0f : 82.0f;
    m_music = GenerateToneSound(baseFreq, 8.0f, Config::MUSIC_VOLUME * 0.15f);
    PlaySound(m_music);
    m_musicTimer = 0.0f;
}

void AudioManager::StopMusic() {
    if (!m_initialised) return;
    StopSound(m_music);
    UnloadSound(m_music);
    m_music = Sound{0};
}

void AudioManager::UpdateMusic(float dt) {
    if (!m_initialised || m_muted) return;
    // Re-trigger music loop periodically to keep it playing
    if (!IsSoundPlaying(m_music)) {
        PlaySound(m_music);
    }
    m_musicTimer += dt;
}
