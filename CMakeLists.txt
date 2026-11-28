#============================================================================
#
# Copyright (C) 2026 Ivan Pinezhaninov <ivan.pinezhaninov@gmail.com>
#
# This file is part of the Path-to-Regex which can be found at
# https://github.com/IvanPinezhaninov/path_to_regex/.
#
# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.
# IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM,
# DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR
# OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR
# THE USE OR OTHER DEALINGS IN THE SOFTWARE.
#
#============================================================================

cmake_minimum_required(VERSION 3.28)

# Qt Creator reads this cache entry during project(), before PROJECT_IS_TOP_LEVEL exists.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  set(QT_CREATOR_ENABLE_MAINTENANCE_TOOL_PROVIDER OFF CACHE BOOL
      "Disable Qt Creator's Qt Maintenance Tool package provider" FORCE)

  # Older Qt Creator kits can keep passing these legacy settings even though
  # current Qt Creator CMake helpers no longer read them. Consume their values
  # so CMake does not report them as unused command-line variables.
  if(DEFINED QT_CREATOR_SKIP_MAINTENANCE_TOOL_PROVIDER)
    set(path_to_regex_legacy_qt_creator_skip "${QT_CREATOR_SKIP_MAINTENANCE_TOOL_PROVIDER}")
  endif()
  if(DEFINED QT_MAINTENANCE_TOOL)
    set(path_to_regex_legacy_qt_maintenance_tool "${QT_MAINTENANCE_TOOL}")
  endif()
endif()

project(path_to_regex LANGUAGES CXX VERSION 1.0.0)

list(PREPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

if(PROJECT_IS_TOP_LEVEL)
  option(BUILD_SHARED_LIBS "Build shared libraries" OFF)
endif()

set(PATH_TO_REGEX_BUNDLED_ABSEIL_VERSION 20250814.1)
set(PATH_TO_REGEX_BUNDLED_GTEST_VERSION 1.15.2)
set(PATH_TO_REGEX_BUNDLED_RE2_VERSION 2025-11-05)

option(PATH_TO_REGEX_BUILD_EXAMPLE "Build example" OFF)
option(PATH_TO_REGEX_BUILD_BENCHMARKS "Build benchmarks" OFF)
option(PATH_TO_REGEX_BUILD_TESTS "Build tests" OFF)
option(PATH_TO_REGEX_CODECOV "Add test coverage" OFF)
option(PATH_TO_REGEX_USE_BUNDLED_RE2 "Build pinned RE2 when no parent target exists" ON)

# Bundled Abseil checks the language mode during configuration.
if(PATH_TO_REGEX_USE_BUNDLED_RE2 AND NOT TARGET re2::re2
   AND NOT DEFINED CMAKE_CXX_STANDARD AND CMAKE_CXX_STANDARD_DEFAULT LESS 17)
  set(CMAKE_CXX_STANDARD 17)
endif()

add_subdirectory(3rdparty)

add_library(${PROJECT_NAME})

add_library("path_to_regex::path_to_regex" ALIAS ${PROJECT_NAME})

set(path_to_regex_private_files
  src/detail/compiled_pattern.cpp
  src/detail/compiled_pattern.h
  src/path_to_regex.cpp
  3rdparty/CMakeLists.txt
  3rdparty/abseil/CMakeLists.txt
  3rdparty/gtest/CMakeLists.txt
  3rdparty/re2/CMakeLists.txt
  cmake/FindRE2.cmake
  CMakeLists.txt
  CMakePresets.json
  LICENSE
  README.md
)

target_sources(${PROJECT_NAME}
  PRIVATE
    ${path_to_regex_private_files}
  PUBLIC
    FILE_SET public_headers TYPE HEADERS
    BASE_DIRS include
    FILES
      include/path_to_regex/export.h
      include/path_to_regex/path_to_regex.h
)

source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}" FILES
  ${path_to_regex_private_files}
  include/path_to_regex/export.h
  include/path_to_regex/path_to_regex.h
)

target_compile_features(${PROJECT_NAME} PUBLIC cxx_std_17)

target_link_libraries(${PROJECT_NAME} PRIVATE
  re2::re2
)

set_target_properties(${PROJECT_NAME} PROPERTIES
  CXX_EXTENSIONS OFF
  CXX_VISIBILITY_PRESET hidden
  POSITION_INDEPENDENT_CODE ON
  SOVERSION ${PROJECT_VERSION_MAJOR}
  VERSION ${PROJECT_VERSION}
  VISIBILITY_INLINES_HIDDEN ON
)

get_target_property(path_to_regex_library_type ${PROJECT_NAME} TYPE)
if(path_to_regex_library_type STREQUAL "SHARED_LIBRARY")
  target_compile_definitions(${PROJECT_NAME}
    PRIVATE PATH_TO_REGEX_LIBRARY_BUILD
    INTERFACE PATH_TO_REGEX_USE_SHARED
  )
endif()

if(PATH_TO_REGEX_CODECOV AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(${PROJECT_NAME} PRIVATE -O0 -g --coverage)
  target_link_options(${PROJECT_NAME} PUBLIC --coverage)
endif()

if(PATH_TO_REGEX_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()

if(PATH_TO_REGEX_BUILD_EXAMPLE)
  add_subdirectory(example)
endif()

if(PATH_TO_REGEX_BUILD_BENCHMARKS)
  add_subdirectory(benchmarks)
endif()
