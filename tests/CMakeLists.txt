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

include(GoogleTest)

function(path_to_regex_add_test target)
  add_executable(${target})
  target_sources(${target} PRIVATE ${ARGN})
  source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}" FILES ${ARGN})
  target_compile_features(${target} PRIVATE cxx_std_17)
  target_link_libraries(${target} PRIVATE
    GTest::gtest_main
    path_to_regex::path_to_regex
  )
  if(WIN32)
    target_compile_definitions(${target} PRIVATE _WIN32_WINNT=0x0A00)
  endif()
  gtest_discover_tests(${target} DISCOVERY_MODE PRE_TEST)
endfunction()

add_subdirectory(allocation)
add_subdirectory(matcher)
add_subdirectory(property)
add_subdirectory(url_routes)
add_subdirectory(url_validation)
