# server/ — the stub of cadence-server (iteration E1): sealed snapshots
# only. A library, so the tests can run it in-process, plus a small
# executable for trials on one machine.
qt_add_library(cadence_server STATIC StubServer.cpp StubServer.h)
target_include_directories(cadence_server PUBLIC ${PROJECT_SOURCE_DIR})
target_link_libraries(cadence_server PUBLIC Qt6::Core Qt6::Network)
cadence_set_warnings(cadence_server)

if(NOT ANDROID AND NOT EMSCRIPTEN)
    qt_add_executable(cadence-server main.cpp)
    target_link_libraries(cadence-server PRIVATE cadence_server)
    cadence_set_warnings(cadence-server)
endif()
