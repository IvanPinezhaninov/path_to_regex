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

if(TARGET GTest::gtest AND TARGET GTest::gtest_main)
  message(STATUS "Using GoogleTest targets provided by the parent project")
  return()
endif()

include(FetchContent)

set(INSTALL_GTEST OFF CACHE BOOL "Disable bundled GoogleTest installation" FORCE)

FetchContent_Declare(
  GTest
  URL https://github.com/google/googletest/releases/download/v${PATH_TO_REGEX_BUNDLED_GTEST_VERSION}/googletest-${PATH_TO_REGEX_BUNDLED_GTEST_VERSION}.tar.gz
  URL_HASH SHA256=7b42b4d6ed48810c5362c265a17faebe90dc2373c885e5216439d37927f02926
  DOWNLOAD_EXTRACT_TIMESTAMP ON
  EXCLUDE_FROM_ALL
  SYSTEM
)
FetchContent_MakeAvailable(GTest)

if(NOT TARGET GTest::gtest OR NOT TARGET GTest::gtest_main)
  message(FATAL_ERROR "The selected GoogleTest dependency must provide GTest::gtest and GTest::gtest_main")
endif()

message(STATUS "Using bundled GoogleTest ${PATH_TO_REGEX_BUNDLED_GTEST_VERSION}")
