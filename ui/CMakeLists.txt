# ui/ — the QML screens and the app executable.
set_source_files_properties(Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_executable(Cadence WIN32 MACOSX_BUNDLE ${PROJECT_SOURCE_DIR}/src/main.cpp)
target_compile_definitions(Cadence PRIVATE CADENCE_VERSION="${PROJECT_VERSION}")

# Android: the name under the icon and the package id (arc42 §7, ADR-003).
# The version code must never go down; it is derived, never typed
# (docs/rollout/04 §C): 1.4.2 -> 10402.
if(ANDROID)
    math(EXPR CADENCE_VERSION_CODE
        "${PROJECT_VERSION_MAJOR} * 10000 + ${PROJECT_VERSION_MINOR} * 100 + ${PROJECT_VERSION_PATCH}")
    set_target_properties(Cadence PROPERTIES
        QT_ANDROID_PACKAGE_NAME "app.cadence.calendar"
        QT_ANDROID_APP_NAME "Cadence"
        QT_ANDROID_VERSION_NAME "${PROJECT_VERSION}"
        QT_ANDROID_VERSION_CODE ${CADENCE_VERSION_CODE}
        QT_ANDROID_TARGET_SDK_VERSION 35
        QT_ANDROID_PACKAGE_SOURCE_DIR "${PROJECT_SOURCE_DIR}/android"
    )

    # HTTPS needs OpenSSL, and Qt for Android ships the TLS plugin without
    # it: the APK builds, runs, and every https request fails before any
    # status code. So the build stops here instead (docs/rollout/04 §A).
    # We ship KDAB's android_openssl (libssl_3.so + libcrypto_3.so).
    if(NOT ANDROID_OPENSSL_DIR)
        if(ANDROID_SDK_ROOT)
            set(ANDROID_OPENSSL_DIR "${ANDROID_SDK_ROOT}/android_openssl")
        elseif(DEFINED ENV{ANDROID_SDK_ROOT})
            set(ANDROID_OPENSSL_DIR "$ENV{ANDROID_SDK_ROOT}/android_openssl")
        endif()
    endif()
    if(NOT ANDROID_OPENSSL_DIR OR NOT EXISTS "${ANDROID_OPENSSL_DIR}/android_openssl.cmake")
        message(FATAL_ERROR
            "Cadence: OpenSSL for Android was not found (looked in '${ANDROID_OPENSSL_DIR}').\n"
            "Get it: git clone https://github.com/KDAB/android_openssl <Android SDK>/android_openssl\n"
            "(or Qt Creator: Preferences > Devices > Android > Android OpenSSL settings).\n"
            "Then pass -DANDROID_OPENSSL_DIR=<that folder>, or set ANDROID_SDK_ROOT.")
    endif()
    include("${ANDROID_OPENSSL_DIR}/android_openssl.cmake")
    add_android_openssl_libraries(Cadence)
endif()

# Without OUTPUT_DIRECTORY the module's folder would be "Cadence", next to
# an executable also called "Cadence": on Linux the link then fails with
# "cannot open output file Cadence: Is a directory".
qt_add_qml_module(Cadence
    URI Cadence
    VERSION 1.0
    OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/qml/Cadence
    QML_FILES
        AppButton.qml
        Badge.qml
        Body.qml
        CalendarPage.qml
        Card.qml
        Chip.qml
        CycleRing.qml
        DayFigure.qml
        Heading.qml
        HormoneChart.qml
        InsightsPage.qml
        LearnPage.qml
        LegendItem.qml
        LockScreen.qml
        LogSheet.qml
        Main.qml
        NumberRow.qml
        PinField.qml
        ScrollPage.qml
        SettingsPage.qml
        SetupPage.qml
        SharePage.qml
        Theme.qml
        TodayPage.qml
        ViewerView.qml
        ToggleRow.qml
)

# The atlas bundle and the sample log travel inside the executable, so the
# app reads no loose files and works the same on Android and WebAssembly.
set(atlas_dir ${PROJECT_SOURCE_DIR}/data/atlas)
set(atlas_files)
foreach(name anatomy ancestry contraception cycle_days fertility glossary hormones
             hormone_series life_stages phases sex_drive)
    set(file ${atlas_dir}/data/${name}.json)
    set_source_files_properties(${file} PROPERTIES QT_RESOURCE_ALIAS ${name}.json)
    list(APPEND atlas_files ${file})
endforeach()
set_source_files_properties(${PROJECT_SOURCE_DIR}/data/cadence-glossary.json
    PROPERTIES QT_RESOURCE_ALIAS cadence-glossary.json)
set_source_files_properties(${atlas_dir}/SOURCES.md PROPERTIES QT_RESOURCE_ALIAS SOURCES.md)
qt_add_resources(Cadence "atlas" PREFIX "/atlas" FILES
    ${atlas_files}
    ${PROJECT_SOURCE_DIR}/data/cadence-glossary.json
    ${atlas_dir}/SOURCES.md
)
set_source_files_properties(${PROJECT_SOURCE_DIR}/tests/fixtures/maya.json
    PROPERTIES QT_RESOURCE_ALIAS maya.json)
set_source_files_properties(${PROJECT_SOURCE_DIR}/data/words/bip39-english.txt
    PROPERTIES QT_RESOURCE_ALIAS bip39-english.txt)
qt_add_resources(Cadence "words" PREFIX "/words" FILES
    ${PROJECT_SOURCE_DIR}/data/words/bip39-english.txt
)
qt_add_resources(Cadence "sample" PREFIX "/sample" FILES
    ${PROJECT_SOURCE_DIR}/tests/fixtures/maya.json
)

target_link_libraries(Cadence PRIVATE
    cadence_vm
    Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2
)
cadence_set_warnings(Cadence)

install(TARGETS Cadence
    BUNDLE DESTINATION .
    RUNTIME DESTINATION .
    LIBRARY DESTINATION .   # on Android the app is a shared library
)
