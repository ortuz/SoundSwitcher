cmake_minimum_required(VERSION 3.21)

project(SoundSwitcher
    VERSION 1.1.0
    DESCRIPTION "Minimal Windows output device switcher"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS
    Core
    Gui
    Widgets
    Qml
    Quick
    QuickControls2
    Network
    Svg
)

qt_standard_project_setup()

configure_file(resources/app.rc.in "${CMAKE_CURRENT_BINARY_DIR}/app.rc" @ONLY)

set(SOUNDSWITCHER_SOURCES
    src/main.cpp
    src/AppController.cpp
    src/AppController.h
    src/AudioManager.cpp
    src/AudioManager.h
    src/DeviceListModel.cpp
    src/DeviceListModel.h
    src/HotkeyManager.cpp
    src/HotkeyManager.h
    src/SettingsStore.cpp
    src/SettingsStore.h
    src/SingleInstance.cpp
    src/SingleInstance.h
    src/ThemePalette.cpp
    src/ThemePalette.h
    src/TrayIconProvider.cpp
    src/TrayIconProvider.h
    resources/resources.qrc
    "${CMAKE_CURRENT_BINARY_DIR}/app.rc"
)

if(MSVC)
    add_compile_options(/utf-8 /permissive- /Zc:__cplusplus)
endif()

add_compile_definitions(
    NOMINMAX
    WIN32_LEAN_AND_MEAN
    _WIN32_WINNT=0x0A00
)

qt_add_executable(SoundSwitcher WIN32 ${SOUNDSWITCHER_SOURCES})

target_include_directories(SoundSwitcher PRIVATE src)
target_compile_definitions(SoundSwitcher PRIVATE SOUNDSWITCHER_VERSION="${PROJECT_VERSION}")

target_link_libraries(SoundSwitcher PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::Network
    Qt6::Svg
    ole32
    oleaut32
    uuid
    propsys
    advapi32
    shell32
    user32
)

set_target_properties(SoundSwitcher PROPERTIES
    OUTPUT_NAME "SoundSwitcher"
    VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
)

install(TARGETS SoundSwitcher RUNTIME DESTINATION .)

option(SOUNDSWITCHER_BUILD_AUDIO_PROBE "Build a console audio probe for diagnostics" ON)
if(SOUNDSWITCHER_BUILD_AUDIO_PROBE)
    add_executable(SoundSwitcherAudioProbe
        tests/audio_probe.cpp
        src/AudioManager.cpp
        src/AudioManager.h
    )
    target_include_directories(SoundSwitcherAudioProbe PRIVATE src)
    target_link_libraries(SoundSwitcherAudioProbe PRIVATE
        Qt6::Core
        ole32
        oleaut32
        uuid
        propsys
    )
    set_target_properties(SoundSwitcherAudioProbe PROPERTIES
        OUTPUT_NAME "SoundSwitcherAudioProbe"
    )
endif()
