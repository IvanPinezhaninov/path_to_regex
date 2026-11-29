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
project(path_to_regex_parent_test LANGUAGES CXX)

list(PREPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_LIST_DIR}/../../cmake")
find_package(RE2 REQUIRED)
# Exercise the default bundled fallback in a fully offline parent build.
set(FETCHCONTENT_FULLY_DISCONNECTED ON)
set(PATH_TO_REGEX_INSTALL ON)
add_subdirectory(../.. matcher)

add_executable(parent_consumer ../package/main.cpp)
target_link_libraries(parent_consumer PRIVATE path_to_regex::path_to_regex)
enable_testing()
add_test(NAME parent_consumer COMMAND parent_consumer)
