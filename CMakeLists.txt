cmake_minimum_required(VERSION 3.20)
project(VSIUI LANGUAGES CXX)

# =============================================================================
# C++20 Standard
# =============================================================================
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# =============================================================================
# Module Path & Compiler Options
# =============================================================================
list(APPEND CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/cmake")
include(CompilerOptions)

# =============================================================================
# Output Directories
# =============================================================================
# Centralize binary output to build/${CMAKE_BUILD_TYPE}/ subdirectories.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/build/${CMAKE_BUILD_TYPE}/bin")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/build/${CMAKE_BUILD_TYPE}/lib")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/build/${CMAKE_BUILD_TYPE}/lib")

# =============================================================================
# Dependencies Setup
# =============================================================================
include(cmake/Vulkan.cmake)
include(cmake/SDL3.cmake)
include(cmake/ImGui.cmake)
include(cmake/NlohmannJson.cmake)

# =============================================================================
# Executable
# =============================================================================
add_executable(VSIUI)

add_subdirectory(src)

target_link_libraries(VSIUI PRIVATE 
    imgui_core 
    imgui_impl
    SDL3::SDL3
    Vulkan::Vulkan
    nlohmann_json::nlohmann_json
)

# =============================================================================
# Post-build: Copy DLLs to output directory (Windows only)
# =============================================================================
# On Windows, shared libraries (.dll) must sit next to the .exe to be found at runtime.
# On Linux, shared libraries (.so) are resolved via RPATH, so no copy is needed.
# $<TARGET_RUNTIME_DLLS:tgt> is empty on non-Windows, which would break copy_if_different.
if(WIN32)
    add_custom_command(
        TARGET VSIUI POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_RUNTIME_DLLS:VSIUI>
            $<TARGET_FILE_DIR:VSIUI>
        COMMAND_EXPAND_LISTS
        COMMENT "Copying runtime DLLs to output directory"
    )
endif()
