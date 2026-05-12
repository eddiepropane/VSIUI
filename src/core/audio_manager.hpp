#pragma once

#include <SDL3/SDL.h>
#include <atomic>
#include <mutex>

namespace app {

// AudioManager: minimalist audio output manager wrapping SDL3 AudioStream
// Capable of synthesizing procedural notification envelopes (sine/dual-tone chimes) asynchronously
class AudioManager
{
public:
    AudioManager();
    ~AudioManager();

    // Non-copyable, non-movable
    AudioManager(const AudioManager&) = delete;
    AudioManager& operator=(const AudioManager&) = delete;

    // Initialize SDL audio stream targeting 32-bit float output
    bool Initialize();

    // Cleanly close stream and device
    void Shutdown();

    // Play procedural notification dual-tone chime asynchronously
    void PlayNotificationChime();

private:
    SDL_AudioStream* m_stream = nullptr;
    std::atomic<bool> m_initialized = false;
    std::mutex m_streamMutex;
};

} // namespace app
