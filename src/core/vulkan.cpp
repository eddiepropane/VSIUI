#include "vulkan.hpp"
#include <imgui.h>
#include <imgui_impl_vulkan.h>
#include <SDL3/SDL_vulkan.h>
#include <stdio.h>
#ifdef IMGUI_IMPL_VULKAN_USE_VOLK
#define VOLK_IMPLEMENTATION
#include <volk.h>
#endif
namespace app {
// =============================================================================
// Constructor / Destructor
// =============================================================================
VulkanContext::VulkanContext() = default;
VulkanContext::~VulkanContext()
{
    Shutdown();
}
// =============================================================================
// Internal: Extension helpers
// =============================================================================
static bool IsExtensionAvailable(const std::vector<VkExtensionProperties>& properties, const char* extension)
{
    for (const VkExtensionProperties& p : properties)
        if (strcmp(p.extensionName, extension) == 0)
            return true;
    return false;
}
// =============================================================================
// Internal: SetupVulkanInstance
// =============================================================================
void VulkanContext::SetupVulkanInstance()
{
    VkResult err;

    // Collect instance extensions
    std::vector<const char*> instance_extensions;
    // Get SDL Vulkan instance extensions
    uint32_t sdl_extensions_count = 0;
    const char* const* sdl_extensions = SDL_Vulkan_GetInstanceExtensions(&sdl_extensions_count);
    for (uint32_t n = 0; n < sdl_extensions_count; n++)
        instance_extensions.push_back(sdl_extensions[n]);
    // On Windows, add surface extensions
    instance_extensions.push_back(VK_KHR_SURFACE_EXTENSION_NAME);
#ifdef VK_KHR_WIN32_SURFACE_EXTENSION_NAME
    instance_extensions.push_back(VK_KHR_WIN32_SURFACE_EXTENSION_NAME);
#endif

    // Enumerate global instance extensions BEFORE creating instance
    // (handle VK_KHR_PORTABILITY_ENUMERATION as a flag, not an extension)
    VkInstanceCreateFlags instanceFlags = 0;
#ifdef VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME
    auto fnEnumerate = (PFN_vkEnumerateInstanceExtensionProperties)
        vkGetInstanceProcAddr(VK_NULL_HANDLE, "vkEnumerateInstanceExtensionProperties");
    if (fnEnumerate)
    {
        uint32_t properties_count = 0;
        fnEnumerate(nullptr, &properties_count, nullptr);
        std::vector<VkExtensionProperties> properties;
        properties.resize(properties_count);
        fnEnumerate(nullptr, &properties_count, properties.data());
        if (IsExtensionAvailable(properties, VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME))
            instanceFlags = VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR;
    }
#endif

    // Create Vulkan Instance (with extensions and flags)
    {
        VkInstanceCreateInfo create_info = {};
        create_info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
        create_info.flags = instanceFlags;
        create_info.enabledExtensionCount = (uint32_t)instance_extensions.size();
        create_info.ppEnabledExtensionNames = instance_extensions.data();
        err = vkCreateInstance(&create_info, nullptr, &m_instance);
        VulkanError::ThrowIfFailed(err, "vkCreateInstance");
#ifdef IMGUI_IMPL_VULKAN_USE_VOLK
        volkLoadInstance(m_instance);
#endif
    }

#ifdef _DEBUG
    // Setup the debug report callback
    auto f_vkCreateDebugReportCallbackEXT = (PFN_vkCreateDebugReportCallbackEXT)
        vkGetInstanceProcAddr(m_instance, "vkCreateDebugReportCallbackEXT");
    if (f_vkCreateDebugReportCallbackEXT)
    {
        VkDebugReportCallbackCreateInfoEXT debug_report_ci = {};
        debug_report_ci.sType = VK_STRUCTURE_TYPE_DEBUG_REPORT_CALLBACK_CREATE_INFO_EXT;
        debug_report_ci.flags = VK_DEBUG_REPORT_ERROR_BIT_EXT |
                                VK_DEBUG_REPORT_WARNING_BIT_EXT |
                                VK_DEBUG_REPORT_PERFORMANCE_WARNING_BIT_EXT;
        f_vkCreateDebugReportCallbackEXT(m_instance, &debug_report_ci, nullptr, &m_debugCallback);
    }
#endif
}
// =============================================================================
// Internal: SetupVulkanDevice
// =============================================================================
void VulkanContext::SetupVulkanDevice()
{
    VkResult err;
    // Select physical device
    m_physicalDevice = ImGui_ImplVulkanH_SelectPhysicalDevice(m_instance);
    if (m_physicalDevice == VK_NULL_HANDLE)
        throw std::runtime_error("Failed to select Vulkan physical device");
    // Select graphics queue family
    m_queueFamily = ImGui_ImplVulkanH_SelectQueueFamilyIndex(m_physicalDevice);
    if (m_queueFamily == static_cast<uint32_t>(-1))
        throw std::runtime_error("Failed to select Vulkan queue family");
    // Create Logical Device
    {
        std::vector<const char*> device_extensions;
        device_extensions.push_back(VK_KHR_SWAPCHAIN_EXTENSION_NAME);
        // Enumerate physical device extensions
        uint32_t properties_count;
        std::vector<VkExtensionProperties> properties;
        vkEnumerateDeviceExtensionProperties(m_physicalDevice, nullptr, &properties_count, nullptr);
        properties.resize(properties_count);
        vkEnumerateDeviceExtensionProperties(m_physicalDevice, nullptr, &properties_count, properties.data());
#ifdef VK_KHR_PORTABILITY_SUBSET_EXTENSION_NAME
        if (IsExtensionAvailable(properties, VK_KHR_PORTABILITY_SUBSET_EXTENSION_NAME))
            device_extensions.push_back(VK_KHR_PORTABILITY_SUBSET_EXTENSION_NAME);
#endif
             static constexpr float kQueuePriority = 1.0f;
        VkDeviceQueueCreateInfo queue_info[1] = {};
        queue_info[0].sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        queue_info[0].queueFamilyIndex = m_queueFamily;
        queue_info[0].queueCount = 1;
        queue_info[0].pQueuePriorities = &kQueuePriority;
        VkDeviceCreateInfo create_info = {};
        create_info.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
        create_info.queueCreateInfoCount = 1;
        create_info.pQueueCreateInfos = queue_info;
        create_info.enabledExtensionCount = (uint32_t)device_extensions.size();
        create_info.ppEnabledExtensionNames = device_extensions.data();
        err = vkCreateDevice(m_physicalDevice, &create_info, nullptr, &m_device);
        VulkanError::ThrowIfFailed(err, "vkCreateDevice");
        vkGetDeviceQueue(m_device, m_queueFamily, 0, &m_queue);
    }
}
// =============================================================================
// Internal: SetupDescriptorPool
// =============================================================================
void VulkanContext::SetupDescriptorPool()
{
    VkResult err;
    VkDescriptorPoolSize pool_sizes[] =
    {
        { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, IMGUI_IMPL_VULKAN_MINIMUM_IMAGE_SAMPLER_POOL_SIZE },
    };
    VkDescriptorPoolCreateInfo pool_info = {};
    pool_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    pool_info.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
    pool_info.maxSets = 0;
    for (VkDescriptorPoolSize& pool_size : pool_sizes)
        pool_info.maxSets += pool_size.descriptorCount;
    pool_info.poolSizeCount = (uint32_t)IM_COUNTOF(pool_sizes);
    pool_info.pPoolSizes = pool_sizes;
    err = vkCreateDescriptorPool(m_device, &pool_info, nullptr, &m_descriptorPool);
    VulkanError::ThrowIfFailed(err, "vkCreateDescriptorPool");
}
// =============================================================================
// Internal: CreateSurface
// =============================================================================
bool VulkanContext::CreateSurface(SDL_Window* window)
{
    if (SDL_Vulkan_CreateSurface(window, m_instance, nullptr, &m_surface) == 0)
    {
        return false;
    }
    return true;
}
// =============================================================================
// Internal: VSyncModeToPresentMode
// =============================================================================
VkPresentModeKHR VulkanContext::VSyncModeToPresentMode(int mode)
{
    switch (mode)
    {
        case 0: return VK_PRESENT_MODE_FIFO_KHR;
        case 2: return VK_PRESENT_MODE_IMMEDIATE_KHR;
        default: return VK_PRESENT_MODE_MAILBOX_KHR;
    }
}

// =============================================================================
// Internal: SetupSwapchain
// =============================================================================
void VulkanContext::SetupSwapchain(int width, int height)
{
    // Check WSI support
    VkBool32 res;
    vkGetPhysicalDeviceSurfaceSupportKHR(m_physicalDevice, m_queueFamily, m_surface, &res);
    if (res != VK_TRUE)
        throw std::runtime_error("No WSI support on selected physical device");
    // Select Surface Format
    const VkFormat requestSurfaceImageFormat[] = {
        VK_FORMAT_B8G8R8A8_UNORM, VK_FORMAT_R8G8B8A8_UNORM,
        VK_FORMAT_B8G8R8_UNORM, VK_FORMAT_R8G8B8_UNORM
    };
    const VkColorSpaceKHR requestSurfaceColorSpace = VK_COLORSPACE_SRGB_NONLINEAR_KHR;
    m_windowData.Surface = m_surface;
    m_windowData.SurfaceFormat = ImGui_ImplVulkanH_SelectSurfaceFormat(
        m_physicalDevice, m_surface, requestSurfaceImageFormat,
        (size_t)IM_COUNTOF(requestSurfaceImageFormat), requestSurfaceColorSpace);
    // Select Present Mode based on configured m_vsyncMode
    VkPresentModeKHR requestedMode = VSyncModeToPresentMode(m_vsyncMode);

    VkPresentModeKHR present_modes[] = { requestedMode, VK_PRESENT_MODE_FIFO_KHR };
    m_windowData.PresentMode = ImGui_ImplVulkanH_SelectPresentMode(
        m_physicalDevice, m_surface, present_modes, IM_COUNTOF(present_modes));
    // Create SwapChain, RenderPass, Framebuffer, etc.
    IM_ASSERT(m_minImageCount >= 2);
    ImGui_ImplVulkanH_CreateOrResizeWindow(
        m_instance, m_physicalDevice, m_device, &m_windowData,
        m_queueFamily, nullptr, width, height, m_minImageCount, 0);
    m_swapChainRebuild = false;
}
// =============================================================================
// Internal: CleanupSwapchain
// =============================================================================
void VulkanContext::CleanupSwapchain()
{
    if (m_windowData.Swapchain != VK_NULL_HANDLE || m_surface != VK_NULL_HANDLE)
    {
        ImGui_ImplVulkanH_DestroyWindow(m_instance, m_device, &m_windowData, nullptr);
        if (m_surface != VK_NULL_HANDLE)
        {
            vkDestroySurfaceKHR(m_instance, m_surface, nullptr);
            m_surface = VK_NULL_HANDLE;
        }
    }
}
// =============================================================================
// Public: Initialize
// =============================================================================
bool VulkanContext::Initialize([[maybe_unused]] SDL_Window* window)
{
    // Follow the exact sequence from example_sdl3_vulkan/main.cpp:
    // SetupVulkan() → physical device → queue family → logical device → descriptor pool
    SetupVulkanInstance();
    SetupVulkanDevice();
    SetupDescriptorPool();
    return true;
}
// =============================================================================
// Public: CreateSurfaceAndSwapchain
// =============================================================================
bool VulkanContext::CreateSurfaceAndSwapchain(SDL_Window* window, int width, int height)
{
    if (!CreateSurface(window))
        return false;
    SetupSwapchain(width, height);
    return true;
}
// =============================================================================
// Public: RebuildSwapchain
// =============================================================================
void VulkanContext::RebuildSwapchain(int width, int height)
{
    // Wait for all in-flight frames to complete before destroying resources
    vkDeviceWaitIdle(m_device);

    // Critical: Set MinImageCount BEFORE CreateOrResizeWindow for Mailbox mode
    // (RESEARCH.md Pattern 2)
    ImGui_ImplVulkan_SetMinImageCount(m_minImageCount);
    ImGui_ImplVulkanH_CreateOrResizeWindow(
        m_instance, m_physicalDevice, m_device, &m_windowData,
        m_queueFamily, nullptr, width, height, m_minImageCount, 0);
    m_windowData.FrameIndex = 0;
    m_swapChainRebuild = false;
}
// =============================================================================
// Public: SetVSyncMode
// =============================================================================
void VulkanContext::SetVSyncMode(int mode)
{
    m_vsyncMode = mode;
    if (m_surface != VK_NULL_HANDLE && m_physicalDevice != VK_NULL_HANDLE)
    {
        VkPresentModeKHR requestedMode = VSyncModeToPresentMode(mode);

        VkPresentModeKHR present_modes[] = { requestedMode, VK_PRESENT_MODE_FIFO_KHR };
        VkPresentModeKHR newMode = ImGui_ImplVulkanH_SelectPresentMode(
            m_physicalDevice, m_surface, present_modes, IM_COUNTOF(present_modes));

        if (newMode != m_windowData.PresentMode)
        {
            vkDeviceWaitIdle(m_device);
            m_windowData.PresentMode = newMode;
            m_swapChainRebuild = true;
        }
    }
}
// =============================================================================
// Public: NeedsRebuild
// =============================================================================
bool VulkanContext::NeedsRebuild() const
{
    return m_swapChainRebuild;
}
// =============================================================================
// Public: Shutdown
// =============================================================================
void VulkanContext::Shutdown()
{
    // Destroy in reverse order of creation:
    // 1. Cleanup swapchain/window data
    if (m_surface != VK_NULL_HANDLE || m_windowData.Swapchain != VK_NULL_HANDLE)
    {
        CleanupSwapchain();
    }
    // 2. Wait for device idle — CRITICAL per RESEARCH.md anti-pattern
    if (m_device != VK_NULL_HANDLE)
    {
        vkDeviceWaitIdle(m_device);
    }
    // 3. Destroy descriptor pool
    if (m_descriptorPool != VK_NULL_HANDLE)
    {
        vkDestroyDescriptorPool(m_device, m_descriptorPool, nullptr);
        m_descriptorPool = VK_NULL_HANDLE;
    }
    // 4. Destroy device
    if (m_device != VK_NULL_HANDLE)
    {
        vkDestroyDevice(m_device, nullptr);
        m_device = VK_NULL_HANDLE;
   }
   // 4.5. Destroy debug report callback
    if (m_debugCallback != VK_NULL_HANDLE)
    {
        auto f_vkDestroyDebugReportCallbackEXT = (PFN_vkDestroyDebugReportCallbackEXT)
            vkGetInstanceProcAddr(m_instance, "vkDestroyDebugReportCallbackEXT");
        if (f_vkDestroyDebugReportCallbackEXT)
            f_vkDestroyDebugReportCallbackEXT(m_instance, m_debugCallback, nullptr);
        m_debugCallback = VK_NULL_HANDLE;
    }
    // 5. Destroy instance
    if (m_instance != VK_NULL_HANDLE)
    {
        vkDestroyInstance(m_instance, nullptr);
        m_instance = VK_NULL_HANDLE;
    }
    // Reset all handles
    m_physicalDevice = VK_NULL_HANDLE;
    m_queue = VK_NULL_HANDLE;
    m_queueFamily = static_cast<uint32_t>(-1);
}

// =============================================================================
// Public: Frame Rendering Pipeline
// =============================================================================

bool VulkanContext::BeginFrame()
{
    if (m_swapChainRebuild)
        return false;

    VkSemaphore image_acquired_semaphore = m_windowData.FrameSemaphores[m_windowData.SemaphoreIndex].ImageAcquiredSemaphore;
    VkResult err = vkAcquireNextImageKHR(m_device, m_windowData.Swapchain, UINT64_MAX, image_acquired_semaphore, VK_NULL_HANDLE, &m_windowData.FrameIndex);
    
    if (err == VK_ERROR_OUT_OF_DATE_KHR || err == VK_SUBOPTIMAL_KHR)
    {
        m_swapChainRebuild = true;
        return false;
    }
    
    VulkanError::ThrowIfFailed(err, "vkAcquireNextImageKHR");

    ImGui_ImplVulkanH_Frame* fd = &m_windowData.Frames[m_windowData.FrameIndex];
    err = vkWaitForFences(m_device, 1, &fd->Fence, VK_TRUE, UINT64_MAX);
    VulkanError::ThrowIfFailed(err, "vkWaitForFences");
    
    err = vkResetFences(m_device, 1, &fd->Fence);
    VulkanError::ThrowIfFailed(err, "vkResetFences");

    err = vkResetCommandPool(m_device, fd->CommandPool, 0);
    VulkanError::ThrowIfFailed(err, "vkResetCommandPool");

    VkCommandBufferBeginInfo info = {};
    info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    info.flags |= VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    err = vkBeginCommandBuffer(fd->CommandBuffer, &info);
    VulkanError::ThrowIfFailed(err, "vkBeginCommandBuffer");

    VkRenderPassBeginInfo rp_info = {};
    rp_info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    rp_info.renderPass = m_windowData.RenderPass;
    rp_info.framebuffer = fd->Framebuffer;
    rp_info.renderArea.extent.width = m_windowData.Width;
    rp_info.renderArea.extent.height = m_windowData.Height;
    rp_info.clearValueCount = 1;
    rp_info.pClearValues = &m_windowData.ClearValue;
    vkCmdBeginRenderPass(fd->CommandBuffer, &rp_info, VK_SUBPASS_CONTENTS_INLINE);

    return true;
}

void VulkanContext::RenderDrawData(ImDrawData* draw_data)
{
    ImGui_ImplVulkanH_Frame* fd = &m_windowData.Frames[m_windowData.FrameIndex];
    ImGui_ImplVulkan_RenderDrawData(draw_data, fd->CommandBuffer);
}

void VulkanContext::EndFrameAndPresent()
{
    ImGui_ImplVulkanH_Frame* fd = &m_windowData.Frames[m_windowData.FrameIndex];
    vkCmdEndRenderPass(fd->CommandBuffer);

    VkSemaphore image_acquired_semaphore = m_windowData.FrameSemaphores[m_windowData.SemaphoreIndex].ImageAcquiredSemaphore;
    VkSemaphore render_complete_semaphore = m_windowData.FrameSemaphores[m_windowData.SemaphoreIndex].RenderCompleteSemaphore;

    VkPipelineStageFlags wait_stage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    VkSubmitInfo info = {};
    info.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    info.waitSemaphoreCount = 1;
    info.pWaitSemaphores = &image_acquired_semaphore;
    info.pWaitDstStageMask = &wait_stage;
    info.commandBufferCount = 1;
    info.pCommandBuffers = &fd->CommandBuffer;
    info.signalSemaphoreCount = 1;
    info.pSignalSemaphores = &render_complete_semaphore;

    VkResult err = vkEndCommandBuffer(fd->CommandBuffer);
    VulkanError::ThrowIfFailed(err, "vkEndCommandBuffer");

    err = vkQueueSubmit(m_queue, 1, &info, fd->Fence);
    VulkanError::ThrowIfFailed(err, "vkQueueSubmit");

    // Present
    VkPresentInfoKHR present_info = {};
    present_info.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    present_info.waitSemaphoreCount = 1;
    present_info.pWaitSemaphores = &render_complete_semaphore;
    present_info.swapchainCount = 1;
    present_info.pSwapchains = &m_windowData.Swapchain;
    present_info.pImageIndices = &m_windowData.FrameIndex;
    
    err = vkQueuePresentKHR(m_queue, &present_info);
    if (err == VK_ERROR_OUT_OF_DATE_KHR || err == VK_SUBOPTIMAL_KHR || err == VK_NOT_READY)
    {
        m_swapChainRebuild = true;
    }
    else
    {
        VulkanError::ThrowIfFailed(err, "vkQueuePresentKHR");
    }

    m_windowData.SemaphoreIndex = (m_windowData.SemaphoreIndex + 1) % m_windowData.SemaphoreCount;
}

} // namespace app
