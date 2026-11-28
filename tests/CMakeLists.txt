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

if(NOT TARGET GTest::gtest)
  include(FetchContent)
  set(PATH_TO_REGEX_GTEST_VERSION 1.15.2)
  FetchContent_Declare(
    GTest
    URL https://github.com/google/googletest/releases/download/v${PATH_TO_REGEX_GTEST_VERSION}/googletest-${PATH_TO_REGEX_GTEST_VERSION}.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP ON
    EXCLUDE_FROM_ALL
    SYSTEM
  )
  FetchContent_MakeAvailable(GTest)
endif()

add_executable(path_to_regex_tests)

set(path_to_regex_test_files
  CMakeLists.txt
  src/main.cpp
  src/url_route_tests.cpp
)

target_sources(path_to_regex_tests PRIVATE ${path_to_regex_test_files})
source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}" FILES ${path_to_regex_test_files})

target_compile_features(path_to_regex_tests PRIVATE cxx_std_17)
target_link_libraries(path_to_regex_tests PRIVATE
  GTest::gtest
  path_to_regex::path_to_regex
)

if(WIN32)
  target_compile_definitions(path_to_regex_tests PRIVATE _WIN32_WINNT=0x0A00)
endif()

include(GoogleTest)
gtest_discover_tests(path_to_regex_tests DISCOVERY_MODE PRE_TEST)
