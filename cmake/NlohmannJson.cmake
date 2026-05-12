# =============================================================================
# Nlohmann JSON - FetchContent
# =============================================================================
include(FetchContent)

# Try to find standard installation first
find_package(nlohmann_json QUIET)

if(nlohmann_json_FOUND)
    message(STATUS "Found nlohmann_json via find_package")
else()
    message(STATUS "nlohmann_json not found via find_package. Using FetchContent fallback.")
    
    FetchContent_Declare(
        nlohmann_json
        GIT_REPOSITORY https://github.com/nlohmann/json.git
        GIT_TAG        v3.11.3
        GIT_SHALLOW    TRUE
        GIT_PROGRESS   TRUE
    )
    
    set(JSON_BuildTests OFF CACHE INTERNAL "")
    FetchContent_MakeAvailable(nlohmann_json)
endif()
