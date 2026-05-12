#include "audio_manager.hpp"
#include "logger.hpp"
#include <mutex>
#include <vector>
#include <cmath>

namespace app {

AudioManager::AudioManager() = default;

AudioManager::~AudioManager()
{
    Shutdown();
}

bool AudioManager::Initialize()
{
    if (m_initialized.exchange(true))
        return true;

    Logger::Info("AudioManager: Initializing SDL3 audio stream output");

    SDL_AudioSpec spec = {};
    spec.format = SDL_AUDIO_F32;
    spec.channels = 1;
    spec.freq = 44100;

    m_stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);
    if (!m_stream)
    {
        Logger::Error(std::string("AudioManager: Failed to open audio device stream: ") + SDL_GetError());
        m_initialized = false;
        return false;
    }

    // Explicitly unpause stream device per SDL3 specification
    if (!SDL_ResumeAudioStreamDevice(m_stream))
    {
        Logger::Warning(std::string("AudioManager: Failed to unpause audio stream device: ") + SDL_GetError());
    }

    Logger::Debug("AudioManager: Audio stream opened successfully (32-bit float, Mono, 44.1kHz)");
    return true;
}

void AudioManager::Shutdown()
{
    if (!m_initialized.exchange(false))
        return;

    Logger::Info("AudioManager: Shutting down SDL3 audio output");
    {
        std::lock_guard<std::mutex> lock(m_streamMutex);
        if (m_stream)
        {
            SDL_DestroyAudioStream(m_stream);
            m_stream = nullptr;
        }
    }
}

void AudioManager::PlayNotificationChime()
{
    {
        std::lock_guard<std::mutex> lock(m_streamMutex);
        if (!m_stream || !m_initialized)
            return;
    }

    Logger::Debug("AudioManager: Synthesizing procedural dual-tone notification chime");

    // Sample rate is 44100 Hz
    // Generate two sweet chime notes: C5 (523.25 Hz) for 0.12s, E5 (659.25 Hz) for 0.18s
    const int sampleRate = 44100;
    const float durationC5 = 0.12f;
    const float durationE5 = 0.18f;
    const int totalSamples = static_cast<int>(sampleRate * (durationC5 + durationE5));

    std::vector<float> samples;
    samples.reserve(totalSamples);

    for (int i = 0; i < totalSamples; ++i)
    {
        float t = static_cast<float>(i) / static_cast<float>(sampleRate);

        float freq = 523.25f; // C5
        float localT = t;
        float segmentDuration = durationC5;

        if (t >= durationC5)
        {
            freq = 659.25f; // E5
            localT = t - durationC5;
            segmentDuration = durationE5;
        }

        // Apply soft smooth ADSR envelope per note segment
        float envelope = 1.0f;
        const float attack = 0.015f;
        const float release = 0.04f;

        if (localT < attack) {
            envelope = localT / attack;
        } else if (localT > segmentDuration - release) {
            envelope = (segmentDuration - localT) / release;
            if (envelope < 0.0f) envelope = 0.0f;
        }

        // Generate sine sample with master volume 0.1f to keep it pleasant and gentle
        float sample = 0.1f * envelope * std::sin(2.0f * 3.1415926535f * freq * localT);
        samples.push_back(sample);
    }

    // Feed generated samples into SDL stream buffer safely
    {
        std::lock_guard<std::mutex> lock(m_streamMutex);
        if (!SDL_PutAudioStreamData(m_stream, samples.data(), static_cast<int>(samples.size() * sizeof(float))))
        {
            Logger::Warning(std::string("AudioManager: Failed to queue chime audio samples: ") + SDL_GetError());
        }
        SDL_ResumeAudioStreamDevice(m_stream);
    }
}

} // namespace app
