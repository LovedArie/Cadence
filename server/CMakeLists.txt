# server/ — cadence-server: sealed snapshots and invite hand-offs.
# A library, so the tests can run it in-process, plus the executable that
# runs on the box. Needs only Qt Core and Network, and no newer than what
# a Linux distribution ships (Qt 6.2), so `-DSERVER_ONLY=ON` builds on
# the box with nothing but qt6-base-dev (docs/rollout/03).
add_library(cadence_server STATIC SnapshotServer.cpp SnapshotServer.h)
set_target_properties(cadence_server PROPERTIES AUTOMOC ON)
target_include_directories(cadence_server PUBLIC ${PROJECT_SOURCE_DIR})
target_link_libraries(cadence_server PUBLIC Qt6::Core Qt6::Network)
cadence_set_warnings(cadence_server)

if(NOT ANDROID AND NOT EMSCRIPTEN)
    add_executable(cadence-server main.cpp)
    target_compile_definitions(cadence-server PRIVATE CADENCE_VERSION="${PROJECT_VERSION}")
    target_link_libraries(cadence-server PRIVATE cadence_server)
    cadence_set_warnings(cadence-server)
endif()
