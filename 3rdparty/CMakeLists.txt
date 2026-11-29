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

if(PATH_TO_REGEX_USE_BUNDLED_RE2 AND NOT TARGET re2::re2)
  # Keep implementation dependencies inside a shared path_to_regex library and
  # make bundled static archives suitable for linking into it.
  if(NOT PATH_TO_REGEX_INSTALL)
    set(path_to_regex_exclude EXCLUDE_FROM_ALL)
  endif()
  set(BUILD_SHARED_LIBS OFF)
  set(CMAKE_POSITION_INDEPENDENT_CODE ON)
endif()

if(PATH_TO_REGEX_USE_BUNDLED_RE2 AND NOT TARGET re2::re2)
  add_subdirectory(abseil)
endif()

add_subdirectory(re2)

if(PATH_TO_REGEX_BUILD_TESTS)
  add_subdirectory(gtest)
endif()
