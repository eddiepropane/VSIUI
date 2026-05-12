# =============================================================================
# Source file registration for gui-test-app
# =============================================================================
# Included by root CMakeLists.txt via add_subdirectory(src).
# Keeps the root CMakeLists.txt clean and makes it easy to add new sources.

# Main entry point
set(SOURCES main.cpp)

# Core sources (explicit list — GLOB_RECURSE is an anti-pattern)
set(CORE_SOURCES
    core/vulkan.cpp
    core/imgui_wrapper.cpp
    core/application.cpp
    core/input_manager.cpp
    core/logger.cpp
    core/task_manager.cpp
    core/audio_manager.cpp
)
list(APPEND SOURCES ${CORE_SOURCES})

# Config sources
set(CONFIG_SOURCES
    config/config.cpp
)
list(APPEND SOURCES ${CONFIG_SOURCES})

# Add to executable
target_sources(gui-test-app PRIVATE ${SOURCES})
