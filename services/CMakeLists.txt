# services/ — Qt Core only: files, atlas content, the CycleService controller.
qt_add_library(cadence_services STATIC
    AppLock.cpp AppLock.h
    AtlasLibrary.cpp AtlasLibrary.h
    CycleService.cpp CycleService.h
    JsonCodec.cpp JsonCodec.h
    JsonStore.cpp JsonStore.h
    Platform.cpp Platform.h
    ReminderService.cpp ReminderService.h
)
target_include_directories(cadence_services PUBLIC ${PROJECT_SOURCE_DIR})
target_link_libraries(cadence_services PUBLIC cadence_core Qt6::Core)
cadence_set_warnings(cadence_services)
