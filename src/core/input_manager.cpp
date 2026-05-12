#include "input_manager.hpp"

#include <iostream>
#include <SDL3/SDL_system.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

namespace app {

static bool SDLCALL Win32MessageHook(void* userdata, MSG* msg)
{
    if (msg->message == WM_INPUT) {
        auto* mgr = static_cast<InputManager*>(userdata);
        mgr->HandleRawInput((void*)msg->lParam);
    }
    return true; // Return true to let the message continue to be processed by SDL
}

InputManager::~InputManager()
{
    // Hooks are cleaned up with the window/SDL automatically, but we can explicitly remove it.
    SDL_SetWindowsMessageHook(nullptr, nullptr);
}

void InputManager::Initialize(SDL_Window* window)
{
    m_window = window;

    // Get underlying Win32 HWND
    HWND hwnd = (HWND)SDL_GetPointerProperty(SDL_GetWindowProperties(window), SDL_PROP_WINDOW_WIN32_HWND_POINTER, NULL);
    if (!hwnd) {
        std::cerr << "InputManager: Failed to get HWND from SDL_Window" << std::endl;
        return;
    }

    // Register Raw Input Device for Keyboard
    RAWINPUTDEVICE rid[1];
    rid[0].usUsagePage = 0x01; // HID_USAGE_PAGE_GENERIC
    rid[0].usUsage = 0x06;     // HID_USAGE_GENERIC_KEYBOARD
    rid[0].dwFlags = RIDEV_INPUTSINK; // Receive input even when in background
    rid[0].hwndTarget = hwnd;

    if (!RegisterRawInputDevices(rid, 1, sizeof(rid[0]))) {
        std::cerr << "InputManager: Failed to register Raw Input Devices" << std::endl;
    } else {
        std::cout << "InputManager: Raw Input Devices registered successfully." << std::endl;
    }

    // Install SDL Windows Message Hook
    SDL_SetWindowsMessageHook(Win32MessageHook, this);
}

void InputManager::HandleRawInput(void* rawInputHandle)
{
    HRAWINPUT hRawInput = (HRAWINPUT)rawInputHandle;
    UINT dwSize = 0;

    // Get data size
    GetRawInputData(hRawInput, RID_INPUT, NULL, &dwSize, sizeof(RAWINPUTHEADER));
    if (dwSize == 0) return;

    // Allocate buffer
    BYTE buffer[1024];
    if (dwSize > sizeof(buffer)) return;

    if (GetRawInputData(hRawInput, RID_INPUT, buffer, &dwSize, sizeof(RAWINPUTHEADER)) != dwSize) {
        return;
    }

    RAWINPUT* raw = (RAWINPUT*)buffer;

    if (raw->header.dwType == RIM_TYPEKEYBOARD) {
        // Only process Key Down events (flags is 0 or RI_KEY_E0)
        // Key Up events have RI_KEY_BREAK (1) or RI_KEY_E0 | RI_KEY_BREAK (3)
        if ((raw->data.keyboard.Flags & RI_KEY_BREAK) == 0) {
            int vkey = raw->data.keyboard.VKey;

            // Look up binding
            auto it = m_keyBindings.find(vkey);
            if (it != m_keyBindings.end()) {
                it->second();
            }
        }
    }
}

// ... common methods below ...

#else

// Non-Windows stub
// NOTE: Global keyboard capture via Raw Input is Windows-only.
// Linux/macOS would require X11/XCB raw input or IOHID respectively.
// Gamepad bindings (SDL_EVENT_GAMEPAD_BUTTON_DOWN) work cross-platform.
namespace app {

InputManager::~InputManager() {}

void InputManager::Initialize(SDL_Window* window)
{
    m_window = window;
    std::cerr << "InputManager: Global keyboard capture requires Windows." << std::endl;
}

void InputManager::HandleRawInput(void* rawInputHandle) {}

#endif // _WIN32

void InputManager::BindGlobalKey(int vkey, std::function<void()> action)
{
    m_keyBindings[vkey] = action;
}

void InputManager::BindGamepadButton(SDL_GamepadButton button, std::function<void()> action)
{
    m_gamepadBindings[(int)button] = action;
}

void InputManager::ProcessEvent(const SDL_Event& event)
{
    // SDL_EVENT_GAMEPAD_BUTTON_DOWN verified against SDL3 3.4.8 API documentation
    if (event.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
        auto it = m_gamepadBindings.find((int)event.gbutton.button);
        if (it != m_gamepadBindings.end()) {
            it->second();
        }
    }
}

} // namespace app
