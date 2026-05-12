#include "imgui_wrapper.hpp"
#include "vulkan.hpp"

#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_vulkan.h>

namespace app {

// =============================================================================
// Constructor / Destructor
// =============================================================================

ImGuiContext::ImGuiContext() : m_vulkanCtx(nullptr)
{
}

ImGuiContext::~ImGuiContext()
{
    Shutdown();
}

// =============================================================================
// Public: Initialize
// =============================================================================

void ImGuiContext::Initialize(SDL_Window* window, VulkanContext& vulkanCtx)
{
    // Verify ImGui version compatibility
    IMGUI_CHECKVERSION();

    // Create ImGui context
    ImGui::CreateContext();

    // Apply dark theme
    ImGui::StyleColorsDark();

    // Premium visual design styling (Curated rich colors & glassmorphism/soft geometry)
    ImGuiStyle& baseStyle = ImGui::GetStyle();
    baseStyle.WindowRounding = 8.0f;
    baseStyle.FrameRounding = 6.0f;
    baseStyle.PopupRounding = 6.0f;
    baseStyle.GrabRounding = 6.0f;
    baseStyle.TabRounding = 6.0f;
    baseStyle.WindowBorderSize = 1.0f;
    baseStyle.FrameBorderSize = 0.0f;

    ImVec4* colors = baseStyle.Colors;
    colors[ImGuiCol_WindowBg]       = ImVec4(0.10f, 0.11f, 0.13f, 0.95f);
    colors[ImGuiCol_FrameBg]        = ImVec4(0.16f, 0.18f, 0.21f, 1.00f);
    colors[ImGuiCol_FrameBgHovered] = ImVec4(0.23f, 0.26f, 0.31f, 1.00f);
    colors[ImGuiCol_FrameBgActive]  = ImVec4(0.28f, 0.32f, 0.39f, 1.00f);
    colors[ImGuiCol_TitleBg]        = ImVec4(0.13f, 0.15f, 0.18f, 1.00f);
    colors[ImGuiCol_TitleBgActive]  = ImVec4(0.16f, 0.18f, 0.21f, 1.00f);
    colors[ImGuiCol_Button]         = ImVec4(0.20f, 0.40f, 0.80f, 1.00f);
    colors[ImGuiCol_ButtonHovered]  = ImVec4(0.26f, 0.48f, 0.88f, 1.00f);
    colors[ImGuiCol_ButtonActive]   = ImVec4(0.16f, 0.32f, 0.68f, 1.00f);
    colors[ImGuiCol_Header]         = ImVec4(0.20f, 0.40f, 0.80f, 0.55f);
    colors[ImGuiCol_HeaderHovered]  = ImVec4(0.20f, 0.40f, 0.80f, 0.80f);
    colors[ImGuiCol_HeaderActive]   = ImVec4(0.20f, 0.40f, 0.80f, 1.00f);

    // Get display content scale
    int displayIndex = SDL_GetPrimaryDisplay();
    if (displayIndex < 0) {
        displayIndex = 0;
    }
    float scale = SDL_GetDisplayContentScale(displayIndex);

    // Apply scale
    ImGuiStyle& style = ImGui::GetStyle();
    style.ScaleAllSizes(scale);
    style.FontScaleDpi = scale;

    // Store window pointer
    m_window = window;

    // Init SDL3 backend for Vulkan
    ImGui_ImplSDL3_InitForVulkan(window);

    // Init Vulkan backend
    ImGui_ImplVulkan_InitInfo init_info = {};
    init_info.Instance = vulkanCtx.GetInstance();
    init_info.PhysicalDevice = vulkanCtx.GetPhysicalDevice();
    init_info.Device = vulkanCtx.GetDevice();
    init_info.QueueFamily = vulkanCtx.GetQueueFamily();
    init_info.Queue = vulkanCtx.GetQueue();
    init_info.DescriptorPool = vulkanCtx.GetDescriptorPool();
    init_info.MinImageCount = vulkanCtx.GetMinImageCount();
    init_info.ImageCount = vulkanCtx.GetWindowData()->ImageCount;
    init_info.PipelineInfoMain.RenderPass = vulkanCtx.GetWindowData()->RenderPass;
    init_info.PipelineInfoMain.Subpass = 0;
    init_info.PipelineInfoMain.MSAASamples = VK_SAMPLE_COUNT_1_BIT;
    init_info.CheckVkResultFn = [](VkResult err) {
        VulkanError::ThrowIfFailed(err, "ImGui Vulkan backend");
    };
    ImGui_ImplVulkan_Init(&init_info);

    // Load default font
    ImGui::GetIO().Fonts->AddFontDefault();
}

// =============================================================================
// Public: SetVulkanContext
// =============================================================================

void ImGuiContext::SetVulkanContext(VulkanContext& vulkanCtx)
{
    m_vulkanCtx = &vulkanCtx;
}

// =============================================================================
// Public: NewFrame
// =============================================================================

void ImGuiContext::NewFrame()
{
    ImGui_ImplVulkan_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();
}

// =============================================================================
// Public: Render
// =============================================================================

void ImGuiContext::Render()
{
    ImGui::Render();
}



// =============================================================================
// Public: Shutdown
// =============================================================================

void ImGuiContext::Shutdown()
{
    // Shutdown in reverse order of initialization:
    // 1. vkDeviceWaitIdle (requires Vulkan device)
    // 2. ImGui_ImplVulkan_Shutdown
    // 3. ImGui_ImplSDL3_Shutdown
    // 4. ImGui::DestroyContext

    if (m_window == nullptr)
        return; // Not initialized, nothing to clean up

    // Wait for device idle before destroying Vulkan resources
    if (m_vulkanCtx != nullptr)
    {
        VkDevice device = m_vulkanCtx->GetDevice();
        if (device != VK_NULL_HANDLE)
        {
            vkDeviceWaitIdle(device);
        }
    }

    ImGui_ImplVulkan_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();

    // Reset state
    m_window = nullptr;
    m_vulkanCtx = nullptr;
}

} // namespace app
