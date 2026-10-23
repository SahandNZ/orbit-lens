cmake_minimum_required(VERSION 3.24)
project(OrbitLens VERSION 0.8.0 LANGUAGES C CXX)
set(CMAKE_CXX_EXTENSIONS OFF)
include(CTest)
add_subdirectory(third_party)

add_library(orbit_engine src/orbital/Gps.cpp)
target_include_directories(orbit_engine PUBLIC src)
target_compile_features(orbit_engine PUBLIC cxx_std_20)
target_link_libraries(orbit_engine PUBLIC glm::glm)
find_package(CURL REQUIRED)
add_library(orbit_desktop
  src/weather/Gibs.cpp
  src/rendering/Weather.cpp
  src/rendering/Stars.cpp
  src/rendering/Window.cpp
  src/rendering/Constellation.cpp
  src/rendering/Earth.cpp
  src/rendering/Image.cpp
  src/ui/Overlay.cpp
  src/ui/Toolbar.cpp
  src/ui/Timeline.cpp
  src/ui/Inspector.cpp)
target_include_directories(orbit_desktop SYSTEM PRIVATE third_party)
target_compile_definitions(orbit_desktop PRIVATE ORBIT_ROOT="${PROJECT_SOURCE_DIR}")
target_include_directories(orbit_desktop PUBLIC src)
target_compile_features(orbit_desktop PUBLIC cxx_std_20)
target_compile_definitions(orbit_desktop PUBLIC GLFW_INCLUDE_NONE)
target_link_libraries(orbit_desktop PRIVATE CURL::libcurl PUBLIC orbit_engine glfw glad_gl imgui glm::glm)
add_executable(OrbitLens src/main.cpp)
target_compile_definitions(OrbitLens PRIVATE ORBIT_ROOT="${PROJECT_SOURCE_DIR}")
target_link_libraries(OrbitLens PRIVATE orbit_desktop)
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
  foreach(target OrbitLens orbit_desktop)
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
  endforeach()
endif()
if(BUILD_TESTING)
  add_executable(engine_tests tests/GpsTests.cpp)
  target_link_libraries(engine_tests PRIVATE orbit_engine GTest::gtest_main)
  add_test(NAME engine COMMAND engine_tests WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
  add_executable(geometry_tests tests/GeometryTests.cpp)
  target_compile_features(geometry_tests PRIVATE cxx_std_20)
  target_include_directories(geometry_tests PRIVATE src)
  target_link_libraries(geometry_tests PRIVATE glm::glm GTest::gtest_main)
  add_test(NAME geometry COMMAND geometry_tests)
  add_executable(window_tests tests/WindowTests.cpp)
  target_link_libraries(window_tests PRIVATE orbit_desktop GTest::gtest_main)
  add_test(NAME desktop COMMAND window_tests)
  target_compile_definitions(window_tests PRIVATE ORBIT_ROOT="${PROJECT_SOURCE_DIR}")
  add_test(NAME startup COMMAND OrbitLens --smoke-test)
  set_tests_properties(desktop startup PROPERTIES TIMEOUT 20 LABELS graphics RUN_SERIAL TRUE)
endif()
