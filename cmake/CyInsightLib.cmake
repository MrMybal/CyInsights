# CyInsights consumes the separately maintained MIT library through its public API.
option(CYINSIGHTS_FETCH_CYINSIGHTLIB "Fetch the pinned CyInsightLib if no installed package is found" ON)
if(TARGET CyInsightLib::CyInsightLib AND TARGET CyInsightLib::Trace)
    return()
endif()

find_package(CyInsightLib 0.1.0 EXACT CONFIG QUIET)
if(NOT CyInsightLib_FOUND)
    if(NOT CYINSIGHTS_FETCH_CYINSIGHTLIB)
        message(FATAL_ERROR "Install CyInsightLib 0.1.0 and set CMAKE_PREFIX_PATH, or enable CYINSIGHTS_FETCH_CYINSIGHTLIB.")
    endif()
    include(FetchContent)
    FetchContent_Declare(CyInsightLib
        GIT_REPOSITORY https://github.com/MrMybal/CyInsightLib.git
        GIT_TAG 467ccdc1af396391bc25e422db8ac6fa4056e194
        GIT_SUBMODULES "")
    # FETCHCONTENT_SOURCE_DIR_CYINSIGHTLIB may point to a local checkout for offline builds.
    FetchContent_MakeAvailable(CyInsightLib)
endif()

if(NOT TARGET CyInsightLib::CyInsightLib OR NOT TARGET CyInsightLib::Trace)
    message(FATAL_ERROR "CyInsightLib must provide both CyInsightLib::CyInsightLib and CyInsightLib::Trace.")
endif()
