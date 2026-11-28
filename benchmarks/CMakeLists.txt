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

add_executable(path_to_regex_benchmark)

set(path_to_regex_benchmark_files
  CMakeLists.txt
  compare.py
  src/main.cpp
)

target_sources(path_to_regex_benchmark PRIVATE ${path_to_regex_benchmark_files})
source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}" FILES ${path_to_regex_benchmark_files})

target_compile_features(path_to_regex_benchmark PRIVATE cxx_std_17)
target_link_libraries(path_to_regex_benchmark PRIVATE path_to_regex::path_to_regex)
