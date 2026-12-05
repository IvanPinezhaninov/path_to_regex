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

project(path_to_regex_package_test LANGUAGES CXX)

# The consumer's module must not shadow the lookup shipped with the static library.
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/FindRE2.cmake"
  [[message(FATAL_ERROR "Consumer FindRE2 unexpectedly selected")]])
list(PREPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_BINARY_DIR}")
find_package(path_to_regex CONFIG REQUIRED)

add_executable(path_to_regex_package_test main.cpp)
target_link_libraries(path_to_regex_package_test PRIVATE path_to_regex::path_to_regex)

enable_testing()
add_test(NAME path_to_regex_package_test COMMAND path_to_regex_package_test)
