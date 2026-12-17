cmake_minimum_required(VERSION 3.24)
project(NumberMemory VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

option(NM_BUILD_TESTS "Build the automated test suite" ON)

# --- Dependencies -----------------------------------------------------------
find_package(SDL3 REQUIRED CONFIG)
find_package(SDL3_ttf REQUIRED CONFIG)

find_package(nlohmann_json 3.11 QUIET CONFIG)
if(NOT nlohmann_json_FOUND)
  include(FetchContent)
  message(STATUS "nlohmann_json not found on system - fetching v3.11.3")
  FetchContent_Declare(nlohmann_json
    URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
    URL_HASH SHA256=d6c65aca6b1ed68e7a182f4757257b107ae403032760ed6ef121c9d55e81757d
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
  FetchContent_MakeAvailable(nlohmann_json)
endif()

# --- Core library (everything except main) ----------------------------------
file(GLOB_RECURSE NM_SOURCES CONFIGURE_DEPENDS
  ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)
list(FILTER NM_SOURCES EXCLUDE REGEX ".*/src/main\\.cpp$")

add_library(nm_core STATIC ${NM_SOURCES})
target_include_directories(nm_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(nm_core PUBLIC SDL3::SDL3 SDL3_ttf::SDL3_ttf nlohmann_json::nlohmann_json)
if(MSVC)
  target_compile_options(nm_core PUBLIC /W4 /permissive- /utf-8)
else()
  target_compile_options(nm_core PUBLIC -Wall -Wextra -Wpedantic -Wno-missing-field-initializers)
endif()

# --- Game executable --------------------------------------------------------
add_executable(NumberMemory WIN32 src/main.cpp)
target_link_libraries(NumberMemory PRIVATE nm_core)

# Copy assets next to the executable so it runs from the build tree.
add_custom_command(TARGET NumberMemory POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory
          ${CMAKE_CURRENT_SOURCE_DIR}/assets $<TARGET_FILE_DIR:NumberMemory>/assets)

if(WIN32)
  add_custom_command(TARGET NumberMemory POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:SDL3::SDL3> $<TARGET_FILE:SDL3_ttf::SDL3_ttf>
            $<TARGET_FILE_DIR:NumberMemory>)
endif()

install(TARGETS NumberMemory RUNTIME DESTINATION .)
install(DIRECTORY assets DESTINATION .)

# --- Tests ------------------------------------------------------------------
if(NM_BUILD_TESTS)
  enable_testing()
  add_executable(nm_tests tests/TestMain.cpp tests/LogicTests.cpp tests/CurseTests.cpp tests/IntegrationTests.cpp)
  target_link_libraries(nm_tests PRIVATE nm_core)
  target_compile_definitions(nm_tests PRIVATE NM_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets")
  add_test(NAME nm_tests COMMAND nm_tests)
  set_tests_properties(nm_tests PROPERTIES ENVIRONMENT "SDL_VIDEO_DRIVER=offscreen;SDL_AUDIO_DRIVER=dummy")
endif()
