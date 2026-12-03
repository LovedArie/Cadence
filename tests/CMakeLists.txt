# Catch2 v2 is bundled as one header (include/catch.hpp). SYSTEM keeps its
# own warnings out of our zero-warnings rule.
add_library(cadence_catch_main STATIC core/main.cpp)
target_include_directories(cadence_catch_main SYSTEM PUBLIC ${PROJECT_SOURCE_DIR}/include)
# Newer glibc made SIGSTKSZ a run-time value, which Catch2 2.13 cannot use.
target_compile_definitions(cadence_catch_main PUBLIC CATCH_CONFIG_NO_POSIX_SIGNALS)

add_executable(core_tests
    core/BacktestTests.cpp
    core/DateTests.cpp
    core/DeriverTests.cpp
    core/FlagAndPatternTests.cpp
    core/MarkerTests.cpp
    core/PredictorTests.cpp
    core/ReminderTests.cpp
    core/ShareFilterTests.cpp
)
target_link_libraries(core_tests PRIVATE cadence_core cadence_catch_main)
cadence_set_warnings(core_tests)
add_test(NAME core_tests COMMAND core_tests)

if(CADENCE_BUILD_APP)
    add_subdirectory(app)
endif()
