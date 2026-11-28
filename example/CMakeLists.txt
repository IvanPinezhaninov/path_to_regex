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

add_executable(path_to_regex_example)

set(path_to_regex_example_files
  CMakeLists.txt
  src/main.cpp
)

target_sources(path_to_regex_example PRIVATE ${path_to_regex_example_files})
source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}" FILES ${path_to_regex_example_files})

target_compile_features(path_to_regex_example PRIVATE cxx_std_17)
target_link_libraries(path_to_regex_example PRIVATE path_to_regex::path_to_regex)

if(WIN32)
  target_compile_definitions(path_to_regex_example PRIVATE _WIN32_WINNT=0x0A00)
endif()

add_custom_target(run_example
  COMMAND $<TARGET_FILE:path_to_regex_example>
  DEPENDS path_to_regex_example
  WORKING_DIRECTORY $<TARGET_FILE_DIR:path_to_regex_example>
  USES_TERMINAL
  VERBATIM
)
