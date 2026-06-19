#pragma once

#include <vulkan/vulkan.h>
#include <SDL3/SDL.h>
#include <stdexcept>
#include <string>
#include <format>
#include <vector>

// Forward declarations
#include <imgui.h>
#include <imgui_impl_vulkan.h>

namespace app {

// D-04: Centralized Vulkan error handler
// Usage: VulkanError::ThrowIfFailed(result, "vkCreateInstance");
namespace VulkanError
{
    inline void ThrowIfFailed(VkResult result, const char* message)
    {
        if (result != VK_SUCCESS)
        {
            throw std::runtime_error(std::format("Vulkan error {}: {}", static_cast<int>(result), message));
        }
    }
}

// VulkanContext: manages all Vulkan resources for the application
// Follows the initialization sequence from example_sdl3_vulkan/main.cpp
class VulkanContext
{
public:
    VulkanContext();
    ~VulkanContext();

    // Non-copyable, non-movable
    VulkanContext(const VulkanContext&) = delete;
    VulkanContext& operator=(const VulkanContext&) = delete;
    VulkanContext(VulkanContext&&) = delete;
    VulkanContext& operator=(VulkanContext&&) = delete;

    // Initialize Vulkan: instance, physical device, logical device, descriptor pool
    // Called after SDL window creation but before surface creation
    bool Initialize(SDL_Window* window);

    // Create the Vulkan surface from the SDL window and set up the swapchain
    bool CreateSurfaceAndSwapchain(SDL_Window* window, int width, int height);

    // Recreate swapchain (called on window resize)
    void RebuildSwapchain(int width, int height);

    // Check if swapchain needs rebuilding
    bool NeedsRebuild() const;
    void SetSwapChainRebuild(bool rebuild) { m_swapChainRebuild = rebuild; }

    // VSync controls
    void SetVSyncMode(int mode);
    int GetVSyncMode() const { return m_vsyncMode; }

    // MinImageCount accessor (used by ImGui backend initialization)
    uint32_t GetMinImageCount() const { return m_minImageCount; }
    void SetMinImageCount(uint32_t count) { m_minImageCount = count; }

    // Shutdown: destroy all Vulkan resources in reverse order
    void Shutdown();

    // Frame rendering
    bool BeginFrame();
    void RenderDrawData(ImDrawData* draw_data);
    void EndFrameAndPresent();

    // Getters for Vulkan handles (used by ImGui wrapper and main loop)
    VkInstance GetInstance() const { return m_instance; }
    VkPhysicalDevice GetPhysicalDevice() const { return m_physicalDevice; }
    VkDevice GetDevice() const { return m_device; }
    VkQueue GetQueue() const { return m_queue; }
    uint32_t GetQueueFamily() const { return m_queueFamily; }
    VkDescriptorPool GetDescriptorPool() const { return m_descriptorPool; }
    ImGui_ImplVulkanH_Window* GetWindowData() { return &m_windowData; }
    const ImGui_ImplVulkanH_Window* GetWindowData() const { return &m_windowData; }

private:
    // Internal setup functions (mirroring SetupVulkan from example)
    void SetupVulkanInstance();
    void SetupVulkanDevice();
    void SetupDescriptorPool();

    // SDL Vulkan surface helper
    bool CreateSurface(SDL_Window* window);

    // Swapchain helpers
    void SetupSwapchain(int width, int height);
    void CleanupSwapchain();

    // State
    VkInstance m_instance = VK_NULL_HANDLE;
    VkPhysicalDevice m_physicalDevice = VK_NULL_HANDLE;
    VkDevice m_device = VK_NULL_HANDLE;
    VkQueue m_queue = VK_NULL_HANDLE;
    uint32_t m_queueFamily = static_cast<uint32_t>(-1);
    VkDescriptorPool m_descriptorPool = VK_NULL_HANDLE;
    VkSurfaceKHR m_surface = VK_NULL_HANDLE;
    VkDebugReportCallbackEXT m_debugCallback = VK_NULL_HANDLE;

    // Window data (managed by ImGui_ImplVulkanH helpers)
    ImGui_ImplVulkanH_Window m_windowData;
    uint32_t m_minImageCount = 2;
    bool m_swapChainRebuild = false;
    int m_vsyncMode = 1; // 0: FIFO, 1: Mailbox, 2: Immediate

    static VkPresentModeKHR VSyncModeToPresentMode(int mode);
};

} // namespace app
