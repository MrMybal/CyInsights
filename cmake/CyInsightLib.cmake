# CyInsights consumes the separately maintained MIT library through its public API.
option(CYINSIGHTS_FETCH_CYINSIGHTLIB "Fetch the pinned CyInsightLib if no installed package is found" ON)
if(TARGET CyInsightLib::CyInsightLib AND TARGET CyInsightLib::Trace)
    return()
endif()

find_package(CyInsightLib 0.1.1 EXACT CONFIG QUIET)
if(NOT CyInsightLib_FOUND)
    if(NOT CYINSIGHTS_FETCH_CYINSIGHTLIB)
        message(FATAL_ERROR "Install CyInsightLib 0.1.1 and set CMAKE_PREFIX_PATH, or enable CYINSIGHTS_FETCH_CYINSIGHTLIB.")
    endif()
    include(FetchContent)
    FetchContent_Declare(CyInsightLib
        GIT_REPOSITORY https://github.com/MrMybal/CyInsightLib.git
        GIT_TAG bc844721f2c1be0d037cc506be4f7d0d921329a4
        GIT_SUBMODULES "")
    # FETCHCONTENT_SOURCE_DIR_CYINSIGHTLIB may point to a local checkout for offline builds.
    function(cyinsights_provide_insight)
        if(CYMCP_ENABLE_INSIGHT)
            set(BUILD_SHARED_LIBS ON)
            set(CYINSIGHTLIB_ENABLED ON)
            set(CYINSIGHTLIB_INSTALL ON)
        endif()
        FetchContent_MakeAvailable(CyInsightLib)
    endfunction()
    cyinsights_provide_insight()
endif()

if(NOT TARGET CyInsightLib::CyInsightLib OR NOT TARGET CyInsightLib::Trace)
    message(FATAL_ERROR "CyInsightLib must provide both CyInsightLib::CyInsightLib and CyInsightLib::Trace.")
endif()
