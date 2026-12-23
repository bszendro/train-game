cmake_minimum_required(VERSION 3.28)
project(ModelTrain LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(TRAIN_WARNINGS_AS_ERRORS "Treat warnings in our own targets as errors" OFF)

include(cmake/Dependencies.cmake)

# Warning flags and warnings-as-errors for our three targets only.
function(train_target_warnings target)
  if(MSVC)
    target_compile_options(${target} PRIVATE /W4)
  else()
    target_compile_options(${target} PRIVATE -Wall -Wextra)
  endif()
  if(TRAIN_WARNINGS_AS_ERRORS)
    set_target_properties(${target} PROPERTIES COMPILE_WARNING_AS_ERROR ON)
  endif()
endfunction()

enable_testing()

# Core library: no SDL, no ImGui.
add_library(train_core STATIC
  core/src/camera.cpp
  core/src/script.cpp
  core/src/piece_type.cpp
  core/src/layout.cpp
  core/src/locomotive.cpp
  core/src/gamemap.cpp
  core/src/drive_box.cpp
  core/src/exact_number.cpp
  core/src/exact_pose.cpp
  core/src/exact_catalog.cpp
  core/src/exact_placement.cpp
  core/src/piece_image.cpp)
target_link_libraries(train_core PUBLIC nlohmann_json::nlohmann_json)
target_include_directories(train_core PUBLIC core/include)
train_target_warnings(train_core)

# Unit tests: link only train_core + Catch2.
add_executable(core_tests
  core/tests/camera_tests.cpp
  core/tests/drive_box_tests.cpp
  core/tests/exact_catalog_tests.cpp
  core/tests/exact_loader_tests.cpp
  core/tests/exact_number_tests.cpp
  core/tests/exact_pose_tests.cpp
  core/tests/layout_tests.cpp
  core/tests/loader_tests.cpp
  core/tests/locomotive_tests.cpp
  core/tests/piece_image_tests.cpp
  core/tests/piece_type_tests.cpp
  core/tests/script_tests.cpp
  core/tests/tolerance_tests.cpp)
target_link_libraries(core_tests PRIVATE train_core Catch2::Catch2WithMain)
target_include_directories(core_tests PRIVATE core/tests)
train_target_warnings(core_tests)
include(Catch)
catch_discover_tests(core_tests)

# The game.
add_executable(model_train game/src/main.cpp game/src/piece_images.cpp game/src/track_draw.cpp)
target_link_libraries(model_train PRIVATE train_core SDL3::SDL3 imgui)
train_target_warnings(model_train)
# A separate target, so an edited GameMap is copied even when the executable is up to date.
add_custom_target(copy_gamemaps ALL
  COMMAND ${CMAKE_COMMAND} -E copy_directory
          ${CMAKE_SOURCE_DIR}/gamemaps $<TARGET_FILE_DIR:model_train>/gamemaps)
add_dependencies(model_train copy_gamemaps)
# Track piece images, copied the same way.
add_custom_target(copy_assets ALL
  COMMAND ${CMAKE_COMMAND} -E copy_directory
          ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:model_train>/assets)
add_dependencies(model_train copy_assets)
