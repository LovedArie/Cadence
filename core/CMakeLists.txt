# core/ — every rule in pure C++17. No Qt here, by design (arc42 §5.1):
# it builds and tests on any machine with only a compiler.
add_library(cadence_core STATIC
    CycleDeriver.cpp
    CycleLog.cpp
    Date.cpp
    FlagRules.cpp
    OvulationDetector.cpp
    PatternFinder.cpp
    Predictor.cpp
    ReminderPlan.cpp
    ShareFilter.cpp
    Stats.cpp
)
target_include_directories(cadence_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_compile_features(cadence_core PUBLIC cxx_std_17)
cadence_set_warnings(cadence_core)
