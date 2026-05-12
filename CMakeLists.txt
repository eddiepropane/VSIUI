cmake_minimum_required(VERSION 3.20)
project(gui-test-app LANGUAGES CXX)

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
# Centralize binary output instead of scattering in build directories.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/out/bin/$<CONFIG>")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/out/lib/$<CONFIG>")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/out/lib/$<CONFIG>")

if(CMAKE_BUILD_TYPE)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/out/build/bin/${CMAKE_BUILD_TYPE}")
    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/out/build/lib/${CMAKE_BUILD_TYPE}")
    set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/out/build/lib/${CMAKE_BUILD_TYPE}")
endif()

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
add_executable(gui-test-app)

add_subdirectory(src)

target_link_libraries(gui-test-app PRIVATE 
    imgui_core 
    imgui_impl
    SDL3::SDL3
    Vulkan::Vulkan
    nlohmann_json::nlohmann_json
)

# =============================================================================
# Post-build: Copy DLLs to output directory
# =============================================================================
# We use $<TARGET_RUNTIME_DLLS:tgt> to automatically collect any required shared libraries
# from our linked dependencies (like SDL3.dll if it was built as shared).
add_custom_command(
    TARGET gui-test-app POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        $<TARGET_RUNTIME_DLLS:gui-test-app>
        $<TARGET_FILE_DIR:gui-test-app>
    COMMAND_EXPAND_LISTS
    COMMENT "Copying runtime DLLs to output directory"
)
