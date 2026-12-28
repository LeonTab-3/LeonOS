cmake_minimum_required(VERSION 3.28)
project(leonos-rahmen LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
add_compile_options(-Wall -Wextra -Wpedantic -Wshadow)

find_package(Qt6 REQUIRED COMPONENTS Gui Test)
find_package(KF6CoreAddons REQUIRED)
find_package(KDecoration3 REQUIRED)
find_package(KF6KirigamiPlatform REQUIRED)

add_library(zeichnen STATIC src/drawing.cpp)
target_include_directories(zeichnen PUBLIC src)
target_link_libraries(zeichnen PUBLIC Qt6::Gui)

# KWin findet den Rahmen über den Dateinamen, siehe kwinrc.
add_library(rahmen MODULE src/bubble_button.cpp src/frame.cpp)
set_target_properties(rahmen PROPERTIES PREFIX "" OUTPUT_NAME org.leonos.rahmen)
target_link_libraries(rahmen PRIVATE zeichnen KDecoration3::KDecoration KF6::CoreAddons)

# Runde Ecken für QML-Programme. Der Dateiname ist der des Moduls von KDE, dem es vorangeht.
add_library(rundung MODULE src/rounding.cpp)
set_target_properties(rundung PROPERTIES PREFIX "" OUTPUT_NAME org.kde.desktop)
target_link_libraries(rundung PRIVATE KF6::KirigamiPlatform)

enable_testing()
add_executable(test_drawing tests/test_drawing.cpp)
target_link_libraries(test_drawing PRIVATE zeichnen Qt6::Test)
add_test(NAME drawing COMMAND test_drawing)
set_tests_properties(drawing PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
# Lässt sich ein Modul laden, fehlt ihm kein Symbol.
add_executable(test_plugin tests/test_plugin.cpp)
target_link_libraries(test_plugin PRIVATE Qt6::Core)
add_test(NAME rahmen COMMAND test_plugin $<TARGET_FILE:rahmen> org.kde.KPluginFactory)
add_test(NAME rundung COMMAND test_plugin $<TARGET_FILE:rundung> org.kde.kirigami.PlatformPluginFactory)
