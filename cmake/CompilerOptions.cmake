# =============================================================================
# Compiler Options — gui-test-app
# =============================================================================
# Configures MSVC-specific flags per AGENTS.md conventions.
# Also provides GCC/Clang fallback flags for future Linux/macOS support.

if(MSVC)
    # Warning level: /W4 (AGENTS.md — not /WX, warnings are not errors)
    add_compile_options(/W4)

    # Correct __cplusplus value for feature testing
    add_compile_options(/Zc:__cplusplus)

    # UTF-8 source and execution character sets
    add_compile_options(/utf-8)

    # Standard C++ exception handling model
    add_compile_options(/EHsc)

    # Debug vs Release configuration
    if(CMAKE_BUILD_TYPE STREQUAL "Debug")
        add_compile_options(/Od /Zi)
        add_compile_definitions(_DEBUG)
    elseif(CMAKE_BUILD_TYPE STREQUAL "Release")
        add_compile_options(/O2 /Zi)
        add_compile_definitions(NDEBUG)
    else()
        # Default to Release behavior for unspecified types
        add_compile_options(/O2 /Zi)
        add_compile_definitions(NDEBUG)
    endif()
endif()

# GCC / Clang fallback for Linux/macOS
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    add_compile_options(-Wall -Wextra -Wpedantic -std=c++20)

    if(CMAKE_BUILD_TYPE STREQUAL "Debug")
        add_compile_options(-g)
        add_compile_definitions(_DEBUG)
    elseif(CMAKE_BUILD_TYPE STREQUAL "Release")
        add_compile_options(-O2)
        add_compile_definitions(NDEBUG)
    endif()
endif()
