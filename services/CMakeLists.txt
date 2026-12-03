# services/ — Qt Core only: files, atlas content, the CycleService controller.
qt_add_library(cadence_services STATIC
    AppLock.cpp AppLock.h
    AtlasLibrary.cpp AtlasLibrary.h
    Crypto.cpp Crypto.h
    CycleService.cpp CycleService.h
    JsonCodec.cpp JsonCodec.h
    JsonStore.cpp JsonStore.h
    Platform.cpp Platform.h
    ReminderService.cpp ReminderService.h
    ShareService.cpp ShareService.h
    Sharing.cpp Sharing.h
    SnapshotCodec.cpp SnapshotCodec.h
    WordCode.cpp WordCode.h
)
target_include_directories(cadence_services PUBLIC ${PROJECT_SOURCE_DIR})
target_link_libraries(cadence_services PUBLIC cadence_core Qt6::Core Qt6::Network cadence_sodium)
cadence_set_warnings(cadence_services)
