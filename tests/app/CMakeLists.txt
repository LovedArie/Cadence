# Tests that need Qt Core: the JSON codec, the store, the atlas content,
# the view models' wording, and the golden fixture shared with the prototype.
qt_add_executable(app_tests
    AtlasTests.cpp
    CryptoTests.cpp
    GoldenTests.cpp
    LockTests.cpp
    ReminderServiceTests.cpp
    ReportTests.cpp
    ShareVMTests.cpp
    SharingFlowTests.cpp
    SharingTests.cpp
    StoreTests.cpp
    ViewModelTests.cpp
    main.cpp
)
target_include_directories(app_tests SYSTEM PRIVATE ${PROJECT_SOURCE_DIR}/include)
target_compile_definitions(app_tests PRIVATE
    CATCH_CONFIG_NO_POSIX_SIGNALS
    CADENCE_SOURCE_DIR="${PROJECT_SOURCE_DIR}"
)
target_link_libraries(app_tests PRIVATE cadence_vm cadence_server Qt6::Core Qt6::Gui)
cadence_set_warnings(app_tests)
add_test(NAME app_tests COMMAND app_tests)
set_tests_properties(app_tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# The real app, started without a screen: every QML file must load, and
# every tab must render, with no warning.
add_test(NAME app_smoke
    COMMAND Cadence --sample --today 2026-12-03 --grab ${CMAKE_BINARY_DIR}/smoke)
set_tests_properties(app_smoke PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software"
    FAIL_REGULAR_EXPRESSION "qrc:|\\.qml:|ReferenceError|TypeError|atlas:"
    TIMEOUT 120
)
