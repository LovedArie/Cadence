cmake_minimum_required(VERSION 3.21)

project(Cadence
    VERSION 0.1.1
    DESCRIPTION "Cycle calendar that learns, explains, and shares on her terms"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# The app needs Qt 6; core/ and its tests need only a compiler. CI builds
# both ways, so a core/ change can never quietly pick up a Qt dependency.
option(CADENCE_BUILD_APP "Build the Qt Quick app (needs Qt 6.9+)" ON)
option(CADENCE_BUILD_TESTS "Build the tests" ON)
option(CADENCE_WERROR "Treat compiler warnings as errors" OFF)

# Definition of done (docs/06_IterationPlan.md): zero warnings with
# -Wall -Wextra -Wpedantic.
function(cadence_set_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive- /utf-8)
        if(CADENCE_WERROR)
            target_compile_options(${target} PRIVATE /WX)
        endif()
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
        if(CADENCE_WERROR)
            target_compile_options(${target} PRIVATE -Werror)
        endif()
    endif()
endfunction()

# The box that runs cadence-server needs none of the app: this builds the
# server alone, against the Qt a Linux distribution ships (docs/rollout/03).
option(SERVER_ONLY "Build only cadence-server (needs Qt 6.2+ Core and Network)" OFF)
if(SERVER_ONLY)
    find_package(Qt6 6.2 REQUIRED COMPONENTS Core Network)
    add_subdirectory(server)
    return()
endif()

add_subdirectory(core)

if(CADENCE_BUILD_APP)
    find_package(Qt6 6.9 REQUIRED COMPONENTS Core Gui Network Qml Quick QuickControls2)
    qt_standard_project_setup(REQUIRES 6.9)
    include(cmake/Libsodium.cmake)
    add_subdirectory(services)
    add_subdirectory(server)
    add_subdirectory(vm)
    add_subdirectory(ui)
endif()

if(CADENCE_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
