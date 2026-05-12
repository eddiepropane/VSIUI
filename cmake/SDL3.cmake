# =============================================================================
# SDL3 - Find or FetchContent
# =============================================================================
include(FetchContent)

# Try to find standard SDL3 installation
find_package(SDL3 QUIET)

if(SDL3_FOUND)
    message(STATUS "Found SDL3 via find_package")
else()
    message(STATUS "SDL3 not found via find_package. Using FetchContent fallback.")

    FetchContent_Declare(
        SDL3
        GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
        GIT_TAG        release-3.4.8 # Adjust tag if needed
        GIT_SHALLOW    TRUE
        GIT_PROGRESS   TRUE
    )
    
    # We only want the core library, disable building tests and examples
    set(SDL_TESTS OFF CACHE BOOL "Disable SDL3 tests" FORCE)
    set(SDL_EXAMPLES OFF CACHE BOOL "Disable SDL3 examples" FORCE)
    
    FetchContent_MakeAvailable(SDL3)
    
    # If SDL3 builds from source, it should define SDL3::SDL3 target.
    # Otherwise, we ensure it's aliased if it created SDL3-shared or SDL3-static.
    if(NOT TARGET SDL3::SDL3)
        if(TARGET SDL3-shared)
            add_library(SDL3::SDL3 ALIAS SDL3-shared)
        elseif(TARGET SDL3-static)
            add_library(SDL3::SDL3 ALIAS SDL3-static)
        endif()
    endif()
endif()
