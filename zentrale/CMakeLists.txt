cmake_minimum_required(VERSION 3.28)
project(leonos-zentrale LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
add_compile_options(-Wall -Wextra -Wpedantic -Wshadow)

find_package(Qt6 REQUIRED COMPONENTS Widgets Test)
find_package(qtermwidget6 REQUIRED)
find_package(LayerShellQt REQUIRED)

add_library(zentrale STATIC
  src/button.cpp
  src/bubble.cpp
  src/gauges.cpp
  src/glass.cpp
  src/header.cpp
  src/icons.cpp
  src/launcher.cpp
  src/metrics.cpp
  src/reveal.cpp
  src/section.cpp
  src/tabs.cpp
  src/terminals.cpp
  src/theme.cpp
  src/window.cpp)
target_include_directories(zentrale PUBLIC src)
target_link_libraries(zentrale PUBLIC Qt6::Widgets qtermwidget6)

add_executable(leonos-zentrale src/main.cpp)
target_link_libraries(leonos-zentrale PRIVATE zentrale LayerShellQt::Interface)
install(TARGETS leonos-zentrale RUNTIME DESTINATION bin)

enable_testing()
foreach(name metrics window)
  add_executable(test_${name} tests/test_${name}.cpp)
  target_link_libraries(test_${name} PRIVATE zentrale Qt6::Test)
  add_test(NAME ${name} COMMAND test_${name})
  set_tests_properties(${name} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endforeach()
