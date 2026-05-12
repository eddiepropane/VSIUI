#pragma once

#include <SDL3/SDL.h>
#include <imgui.h>

namespace app {

class VulkanContext; // Forward declaration

// ImGuiContext: manages ImGui lifecycle, frame rendering, and presentation
// Integrates with VulkanContext for the rendering pipeline
class ImGuiContext
{
public:
    ImGuiContext();
    ~ImGuiContext();

    // Non-copyable
    ImGuiContext(const ImGuiContext&) = delete;
    ImGuiContext& operator=(const ImGuiContext&) = delete;

    // Initialize ImGui: context, style, backends, fonts
    // Must be called after VulkanContext::CreateSurfaceAndSwapchain
    void Initialize(SDL_Window* window, VulkanContext& vulkanCtx);

    // Set VulkanContext reference for rendering and Shutdown
    void SetVulkanContext(VulkanContext& vulkanCtx);

    // Start a new frame — must be called every frame before ImGui drawing
    void NewFrame();

    // End ImGui frame and generate draw data
    void Render();

    // Shutdown: destroy in reverse order of initialization
    void Shutdown();

 private:
    // Window pointer for ImGui backend
    SDL_Window* m_window = nullptr;

    // Vulkan context reference for Shutdown (vkDeviceWaitIdle)
    VulkanContext* m_vulkanCtx = nullptr;
};

} // namespace app
