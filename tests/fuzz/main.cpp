/******************************************************************************
**
** Copyright (C) 2026 Ivan Pinezhaninov <ivan.pinezhaninov@gmail.com>
**
** This file is part of the Path-to-Regex which can be found at
** https://github.com/IvanPinezhaninov/path_to_regex/.
**
** THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
** IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
** FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.
** IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM,
** DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR
** OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR
** THE USE OR OTHER DEALINGS IN THE SOFTWARE.
**
******************************************************************************/

#include <array>
#include <cstdint>
#include <cstdlib>
#include <path_to_regex/path_to_regex.h>
#include <stdexcept>

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size)
{
  if (!size || size > 4096) return 0;
  const std::string_view input{reinterpret_cast<const char*>(data), size};
  const auto split = input.find('\n');
  const path_to_regex::url_path_view path{split == input.npos ? input : input.substr(split + 1)};
  path_to_regex::matcher_options options;
  options.syntax = path_to_regex::pattern_syntax::url_path;
  options.constraint_segment_limit = 256;
  path_to_regex::matcher::parameters params;
  try {
    const auto compiled = path_to_regex::match(input.substr(0, split), options);
    // Keep generated matching cases small enough for a bounded fuzz iteration.
    if (compiled.source().size() <= 96 && path.source().size() <= 96) {
      if (compiled.match(path, params)) {
        if (!path.valid() || compiled.indexable_segment_count() > path.size()) std::abort();
        for (std::size_t i = 0; i < compiled.indexable_segment_count(); ++i) {
          const auto literal = compiled.indexable_literal(i);
          if (literal && *literal != path.data()[i]) std::abort();
        }
      } else if (params.matched() || !params.empty()) {
        std::abort();
      }
    }
  } catch (const std::invalid_argument&) {
  }
  static const auto patterns = [options] {
    auto prefix = options;
    prefix.mode = path_to_regex::match_mode::prefix;
    return std::array{path_to_regex::match("/api", prefix),
                      path_to_regex::match("/users/:id([0-9]+)", options),
                      path_to_regex::match("/files/:name.:ext", options),
                      path_to_regex::match("/:locale?/users/:id", options),
                      path_to_regex::match("/objects/:id(uuid)", options),
                      path_to_regex::match("/files/*path", options)};
  }();
  for (const auto& pattern : patterns)
    pattern.match(path, params);
  return 0;
}
