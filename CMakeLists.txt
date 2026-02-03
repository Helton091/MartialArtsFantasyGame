cmake_minimum_required(VERSION 3.20)

set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

project(XiuXianTacticsMVP LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
set(BUILD_TESTING OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
  raylib
  GIT_REPOSITORY https://github.com/raysan5/raylib.git
  GIT_TAG 5.0
)

FetchContent_MakeAvailable(raylib)

add_executable(xiuxian_mvp)

target_sources(xiuxian_mvp PRIVATE
  src/app/main.cpp
  src/core/state/board_state.h
  src/core/state/game_state.h
  src/core/state/unit_state.h
  src/core/sim/action.h
  src/core/systems/combat_system.cpp
  src/core/systems/combat_system.h
  src/core/systems/movement_system.cpp
  src/core/systems/movement_system.h
  src/core/systems/cultivation_system.cpp
  src/core/systems/cultivation_system.h
  src/core/systems/spell_system.cpp
  src/core/systems/spell_system.h
  src/core/systems/turn_system.cpp
  src/core/systems/turn_system.h
  src/core/derivation/attribute_derivation.cpp
  src/core/derivation/attribute_derivation.h
  src/core/derivation/fate_profile.h
  src/core/derivation/siphash24.cpp
  src/core/derivation/siphash24.h
  src/engine/input/input_mapper.cpp
  src/engine/input/input_mapper.h
  src/engine/render/renderer2d.cpp
  src/engine/render/renderer2d.h
)

target_include_directories(xiuxian_mvp PRIVATE src)

target_link_libraries(xiuxian_mvp PRIVATE raylib)

if (MSVC)
  target_compile_options(xiuxian_mvp PRIVATE /W4 /permissive-)
else()
  target_compile_options(xiuxian_mvp PRIVATE -Wall -Wextra -Wpedantic)
endif()

