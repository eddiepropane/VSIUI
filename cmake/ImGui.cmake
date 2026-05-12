# =============================================================================
# ImGui - Find or FetchContent
# =============================================================================
include(FetchContent)

# Try to find installed ImGui (though this is rare unless installed via vcpkg/conan)
find_package(imgui QUIET)

if(imgui_FOUND)
    message(STATUS "Found ImGui via find_package")
    # Some package managers provide imgui::imgui target, ensure we set up our expected
    # imgui_core and imgui_impl aliases so the rest of the project builds seamlessly
    if(TARGET imgui::imgui)
        add_library(imgui_core ALIAS imgui::imgui)
        # Note: Package manager might not bundle the specific backends we need (SDL3 + Vulkan),
        # so this path might require manual backend compilation if they are missing.
    endif()
else()
    message(STATUS "ImGui not found via find_package. Using FetchContent fallback.")

    FetchContent_Declare(
        ImGui
        GIT_REPOSITORY https://github.com/ocornut/imgui.git
        GIT_TAG v1.92.7
        GIT_SHALLOW TRUE
        GIT_PROGRESS TRUE
    )
    FetchContent_MakeAvailable(ImGui)

    # Create imgui_core library target with core sources
    set(IMGUI_CORE_SOURCES
        ${imgui_SOURCE_DIR}/imgui.cpp
        ${imgui_SOURCE_DIR}/imgui_demo.cpp
        ${imgui_SOURCE_DIR}/imgui_draw.cpp
        ${imgui_SOURCE_DIR}/imgui_tables.cpp
        ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    )

    add_library(imgui_core STATIC ${IMGUI_CORE_SOURCES})

    target_include_directories(imgui_core PUBLIC
        ${imgui_SOURCE_DIR}
        ${imgui_SOURCE_DIR}/backends
    )

    # Create imgui_impl library target with backend sources (SDL3 + Vulkan)
    set(IMGUI_IMPL_SOURCES
        ${imgui_SOURCE_DIR}/backends/imgui_impl_sdl3.cpp
        ${imgui_SOURCE_DIR}/backends/imgui_impl_vulkan.cpp
    )

    add_library(imgui_impl STATIC ${IMGUI_IMPL_SOURCES})

    target_include_directories(imgui_impl PUBLIC
        ${imgui_SOURCE_DIR}
        ${imgui_SOURCE_DIR}/backends
    )

    # Note: Link to SDL3 and Vulkan. 
    # These dependencies must be available (which they are, as we process them before ImGui)
    target_link_libraries(imgui_impl PUBLIC
        imgui_core
        Vulkan::Vulkan
        SDL3::SDL3
    )
endif()
