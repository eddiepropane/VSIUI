# =============================================================================
# Vulkan SDK - Find or FetchContent
# =============================================================================
include(FetchContent)

# Try to find standard Vulkan installation
find_package(Vulkan QUIET)

if(Vulkan_FOUND)
    message(STATUS "Found Vulkan SDK at ${Vulkan_INCLUDE_DIR}")
else()
    message(STATUS "Vulkan SDK not found via find_package. Using FetchContent fallback.")

    # Fetch Vulkan Headers
    FetchContent_Declare(
        VulkanHeaders
        GIT_REPOSITORY https://github.com/KhronosGroup/Vulkan-Headers.git
        GIT_TAG        main # Or a specific tag like v1.3.268
    )
    FetchContent_MakeAvailable(VulkanHeaders)

    # Note: Fetching Vulkan-Loader is complex and highly platform-dependent.
    # For a minimal fallback on Windows, we usually link to the system vulkan-1.dll
    # which is installed by graphics drivers. We just need the headers to compile.
    # We will create an INTERFACE target similar to Vulkan::Vulkan that just includes headers
    # and links against the system vulkan-1 if needed, though often we can load it dynamically.

    add_library(Vulkan_Headers_Target INTERFACE)
    target_include_directories(Vulkan_Headers_Target INTERFACE ${vulkanheaders_SOURCE_DIR}/include)
    
    # On Windows, we'll try to find the standard system vulkan-1.lib if possible, 
    # but typically dynamically loading it (e.g. via Volk) is safer if SDK is missing.
    # Since the project relies on direct linkage, we add vulkan-1.lib.
    if(WIN32)
        # Assuming vulkan-1.lib is in the path, otherwise we leave it to link failures to warn the user.
        target_link_libraries(Vulkan_Headers_Target INTERFACE vulkan-1)
    else()
        target_link_libraries(Vulkan_Headers_Target INTERFACE vulkan)
    endif()

    add_library(Vulkan::Vulkan ALIAS Vulkan_Headers_Target)
endif()
