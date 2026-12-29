cmake_minimum_required(VERSION 3.22)
project(pomogum VERSION 0.4.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()
add_compile_options(-Wall -Wextra)

find_package(Qt6 6.8 REQUIRED COMPONENTS Core Gui Widgets DBus Multimedia Quick Test QuickTest)
qt_standard_project_setup(REQUIRES 6.8)
include(GNUInstallDirs)

# timer, tasks and log file: no windows, fully tested
qt_add_library(core STATIC
    src/core/Clock.h
    src/core/Day.h src/core/Day.cpp
    src/core/DayClock.h src/core/DayClock.cpp
    src/core/DayData.h
    src/core/LogFile.h src/core/LogFile.cpp
    src/core/LogFormat.h src/core/LogFormat.cpp
    src/core/PomodoroTimer.h src/core/PomodoroTimer.cpp
    src/core/Settings.h src/core/Settings.cpp
    src/core/TimerStore.h src/core/TimerStore.cpp
    src/core/Today.h src/core/Today.cpp
)
target_include_directories(core PUBLIC src)
target_link_libraries(core PUBLIC Qt6::Core)

# the interface: the bunny picture, the pixel controls and every view
set_source_files_properties(qml/controls/Style.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
qt_add_library(controls STATIC)
qt_add_qml_module(controls
    URI Bunny.Controls
    VERSION 1.0
    RESOURCE_PREFIX /qt/qml
    OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/Bunny/Controls
    QML_FILES
        qml/controls/FocusRing.qml qml/controls/NewLine.qml qml/controls/PixelButton.qml qml/controls/PixelCheck.qml qml/controls/PixelChoice.qml
        qml/controls/PixelField.qml qml/controls/PixelIcon.qml qml/controls/PixelScrollBar.qml
        qml/controls/PixelText.qml qml/controls/Section.qml qml/controls/Stepper.qml qml/controls/Style.qml qml/controls/TextButton.qml
    RESOURCES assets/fonts/VT323-Regular.ttf assets/fonts/Silkscreen-Regular.ttf
)
target_link_libraries(controls PUBLIC Qt6::Quick)

qt_add_library(ui STATIC)
qt_add_qml_module(ui
    URI Bunny
    VERSION 1.0
    RESOURCE_PREFIX /qt/qml
    OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/Bunny
    DEPENDENCIES TARGET controls
    QML_FILES
        qml/BunnyMotion.qml qml/EditLine.qml qml/LogQuestion.qml qml/Main.qml qml/Notice.qml qml/QuitQuestion.qml
        qml/SettingsPanel.qml qml/SkipQuestion.qml qml/TaskList.qml qml/TaskRow.qml qml/TimerPanel.qml
    SOURCES
        src/art/BunnyArt.h src/art/BunnyArt.cpp
        src/art/BunnyItem.h src/art/BunnyItem.cpp
)
target_include_directories(ui PUBLIC src src/art)
target_link_libraries(ui PUBLIC Qt6::Quick controls controlsplugin)

# everything that talks to the desktop
qt_add_library(desktop STATIC
    src/desktop/BunnyWindow.h src/desktop/BunnyWindow.cpp
    src/desktop/DesktopSettings.h src/desktop/DesktopSettings.cpp
    src/desktop/FilePicker.h src/desktop/FilePicker.cpp
    src/desktop/FullscreenWatch.h src/desktop/FullscreenWatch.cpp
    src/desktop/Notifier.h src/desktop/Notifier.cpp
    src/desktop/PanelTimer.h src/desktop/PanelTimer.cpp
    src/desktop/ScreenLock.h src/desktop/ScreenLock.cpp
    src/desktop/ScreenScale.h src/desktop/ScreenScale.cpp
    src/desktop/Sounds.h src/desktop/Sounds.cpp
)
qt_add_resources(desktop sounds PREFIX /sounds BASE assets/sounds FILES
    assets/sounds/break.wav assets/sounds/pop.wav assets/sounds/start.wav assets/sounds/task.wav assets/sounds/tick.wav)
qt_add_resources(desktop panel PREFIX / BASE assets/icons FILES assets/icons/panel.png)
find_library(XCB xcb REQUIRED)
target_link_libraries(desktop PUBLIC core ui Qt6::DBus Qt6::Widgets PRIVATE Qt6::Multimedia ${XCB})

add_executable(pomogum src/main.cpp)
target_link_libraries(pomogum PRIVATE desktop uiplugin)

install(TARGETS pomogum)
# With the whole path of the program: the desktop may not look in ~/.local/bin.
set(DESKTOP_FILE io.github.pomogum.Pomogum.desktop)
install(CODE "
    file(READ \"${CMAKE_CURRENT_SOURCE_DIR}/assets/${DESKTOP_FILE}\" entry)
    string(REPLACE \"Exec=\" \"Exec=\${CMAKE_INSTALL_PREFIX}/${CMAKE_INSTALL_BINDIR}/\" entry \"\${entry}\")
    file(WRITE \"${CMAKE_CURRENT_BINARY_DIR}/${DESKTOP_FILE}\" \"\${entry}\")")
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/${DESKTOP_FILE} DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
foreach(size 128x128 256x256 512x512)
    install(FILES assets/icons/${size}/io.github.pomogum.Pomogum.png
            DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/${size}/apps)
endforeach()
# the licences of the code and of the two fonts inside the program
install(FILES LICENSE DESTINATION ${CMAKE_INSTALL_DOCDIR} RENAME copyright)
install(FILES assets/fonts/VT323-OFL.txt assets/fonts/Silkscreen-OFL.txt DESTINATION ${CMAKE_INSTALL_DOCDIR})
# An older icon-theme.cache would hide the new icon: a newer folder makes the desktop ignore it.
install(CODE "file(TOUCH \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}/${CMAKE_INSTALL_DATADIR}/icons/hicolor\")")

enable_testing()
add_subdirectory(tests)

# One file to install on Ubuntu: `cpack -G DEB --config build/CPackConfig.cmake -B build`.
# Qt's private parts change with every Qt version, so the file fits only the Ubuntu version it is built on.
set(CPACK_GENERATOR DEB)
set(CPACK_SET_DESTDIR ON)   # so that the menu entry points to /usr/bin
set(CPACK_INSTALL_PREFIX /usr)
set(CPACK_STRIP_FILES ON)
set(CPACK_PACKAGE_CONTACT "Pomogum contributors")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Focus timer and small to-do list, held by a pixel bunny")
set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
set(CPACK_DEBIAN_PACKAGE_SECTION utils)
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
set(CPACK_DEBIAN_PACKAGE_DEPENDS "qml6-module-qtquick, qml6-module-qtquick-window, qml6-module-qtquick-templates, xwayland")
include(CPack)
