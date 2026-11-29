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

#ifndef PATH_TO_REGEX_DETAIL_COMPILED_PATTERN_H
#define PATH_TO_REGEX_DETAIL_COMPILED_PATTERN_H

#include <memory>
#include <string>
#include <string_view>

#include <path_to_regex/path_to_regex.h>

namespace path_to_regex::details {

class compiled_pattern;

[[nodiscard]] std::string percent_decode(std::string_view value);

[[nodiscard]] std::shared_ptr<const compiled_pattern> compile_pattern(std::string_view source, matcher_options options);

[[nodiscard]] bool match_pattern(const compiled_pattern& pattern, std::string_view path, matcher::view_result& output);

[[nodiscard]] bool match_pattern(const compiled_pattern& pattern, const url_path_view& path,
                                 matcher::parameters& output);

[[nodiscard]] const std::string& pattern_source(const compiled_pattern& pattern) noexcept;

[[nodiscard]] std::size_t indexable_segment_count(const compiled_pattern& pattern) noexcept;

[[nodiscard]] std::optional<std::string_view> indexable_literal(const compiled_pattern& pattern,
                                                                std::size_t index) noexcept;

} // namespace path_to_regex::details

#endif // PATH_TO_REGEX_DETAIL_COMPILED_PATTERN_H
