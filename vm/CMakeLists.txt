# vm/ — thin view models: Qt properties and invokables over core/ and
# services/. All logic stays out of QML (ADR-011).
qt_add_library(cadence_vm STATIC
    CalendarModel.cpp CalendarModel.h
    InsightsVM.cpp InsightsVM.h
    LearnVM.cpp LearnVM.h
    LockVM.cpp LockVM.h
    LogVM.cpp LogVM.h
    ReportBuilder.cpp ReportBuilder.h
    SettingsVM.cpp SettingsVM.h
    ShareVM.cpp ShareVM.h
    TodayVM.cpp TodayVM.h
    Words.cpp Words.h
)
target_include_directories(cadence_vm PUBLIC ${PROJECT_SOURCE_DIR})
target_link_libraries(cadence_vm PUBLIC cadence_services Qt6::Core Qt6::Gui)
cadence_set_warnings(cadence_vm)
