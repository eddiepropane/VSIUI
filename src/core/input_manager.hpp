#pragma once

#include <SDL3/SDL.h>
#include <functional>
#include <unordered_map>

namespace app {

class InputManager
{
public:
    InputManager() = default;
    ~InputManager();

    // Setup raw input listening and message hooks
    void Initialize(SDL_Window* window);

    // Bind a global keyboard key (Windows Virtual Key, e.g. VK_F10)
    void BindGlobalKey(int vkey, std::function<void()> action);

    // Bind a global gamepad button
    void BindGamepadButton(SDL_GamepadButton button, std::function<void()> action);

    // Must be called in the SDL event loop to process gamepad input
    void ProcessEvent(const SDL_Event& event);

    // Internal Raw Input handler (called from Win32 hook)
    void HandleRawInput(void* rawInputHandle);

private:
    SDL_Window* m_window = nullptr;

    // Action maps
    std::unordered_map<int, std::function<void()>> m_keyBindings;
    std::unordered_map<int, std::function<void()>> m_gamepadBindings;
};

} // namespace app
