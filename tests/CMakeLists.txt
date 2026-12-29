function(bunny_test name file)
    add_executable(${name} ${file})
    target_link_libraries(${name} PRIVATE ${ARGN} Qt6::Test)
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 60)
endfunction()

bunny_test(tst_settings core/tst_settings.cpp core)
bunny_test(tst_bunnyart art/tst_bunnyart.cpp ui)
target_compile_definitions(tst_bunnyart PRIVATE REFERENCE="${CMAKE_CURRENT_SOURCE_DIR}/art/reference")
bunny_test(tst_screenscale desktop/tst_screenscale.cpp desktop)
# with a login service of its own, on a private bus
add_executable(tst_screenlock desktop/tst_screenlock.cpp)
target_link_libraries(tst_screenlock PRIVATE desktop Qt6::Test)
add_test(NAME tst_screenlock COMMAND dbus-run-session -- $<TARGET_FILE:tst_screenlock>)
set_tests_properties(tst_screenlock PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 60)
bunny_test(tst_paneltimer desktop/tst_paneltimer.cpp desktop)
bunny_test(tst_sounds desktop/tst_sounds.cpp desktop)
# without a sound server, so the tests are never heard
set_tests_properties(tst_sounds PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;PULSE_SERVER=none;PIPEWIRE_REMOTE=none")
bunny_test(tst_dayclock core/tst_dayclock.cpp core)
bunny_test(tst_day core/tst_day.cpp core)
bunny_test(tst_logformat core/tst_logformat.cpp core)
bunny_test(tst_logfile core/tst_logfile.cpp core)
bunny_test(tst_timer core/tst_timer.cpp core)
bunny_test(tst_timerstore core/tst_timerstore.cpp core)

# the interface, used with the keyboard only
add_executable(tst_qml qml/main.cpp)
target_link_libraries(tst_qml PRIVATE core ui uiplugin controlsplugin Qt6::QuickTest)
target_compile_definitions(tst_qml PRIVATE QUICK_TEST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/qml")
add_test(NAME tst_qml COMMAND tst_qml)
set_tests_properties(tst_qml PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 120)

# the real window in an invisible GNOME session; skipped where GNOME is not installed
add_test(NAME window_check COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/desktop/gnome-session.sh 2
    bash ${CMAKE_CURRENT_SOURCE_DIR}/desktop/window-check.sh $<TARGET_FILE:pomogum>)
add_test(NAME window_top COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/desktop/gnome-session.sh 1.5
    bash ${CMAKE_CURRENT_SOURCE_DIR}/desktop/window-check.sh $<TARGET_FILE:pomogum> top)
add_test(NAME window_panel COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/desktop/gnome-session.sh 1.5
    bash ${CMAKE_CURRENT_SOURCE_DIR}/desktop/window-check.sh $<TARGET_FILE:pomogum> panel)
add_test(NAME window_sizes COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/desktop/gnome-session.sh 2
    bash ${CMAKE_CURRENT_SOURCE_DIR}/desktop/window-check.sh $<TARGET_FILE:pomogum> sizes)
set_tests_properties(window_check window_top window_panel window_sizes PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 70)
