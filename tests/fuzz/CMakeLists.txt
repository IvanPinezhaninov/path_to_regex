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

set(fuzz_seeds
  seeds/composite seeds/constrained seeds/invalid seeds/optional
  seeds/optional_group seeds/uuid seeds/wildcard
)
set_source_files_properties(${fuzz_seeds} PROPERTIES HEADER_FILE_ONLY ON)
add_executable(path_to_regex_fuzz main.cpp CMakeLists.txt ${fuzz_seeds})
source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}" FILES main.cpp CMakeLists.txt ${fuzz_seeds})
target_link_libraries(path_to_regex_fuzz PRIVATE path_to_regex::path_to_regex)
target_compile_options(path_to_regex_fuzz PRIVATE -fsanitize=fuzzer)
target_link_options(path_to_regex_fuzz PRIVATE -fsanitize=fuzzer)
