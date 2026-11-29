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

#include <gtest/gtest.h>
#include <path_to_regex/path_to_regex.h>

#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace {

using captures = std::pair<std::string_view, std::string_view>;

std::optional<captures> reference_match(std::string_view segment, std::string_view delimiter, std::string_view suffix,
                                        std::size_t limit)
{
  if (segment.size() <= suffix.size() || segment.substr(segment.size() - suffix.size()) != suffix) return std::nullopt;
  segment.remove_suffix(suffix.size());

  auto position = segment.find(delimiter, 1);
  while (position != std::string_view::npos) {
    const auto right = segment.substr(position + delimiter.size());
    if (!right.empty() && right.size() <= limit) return captures{segment.substr(0, position), right};
    position = segment.find(delimiter, position + 1);
  }
  return std::nullopt;
}

void generate_strings(std::vector<std::string>& values, std::string& current, std::size_t remaining)
{
  values.push_back(current);
  if (remaining == 0) return;
  for (const char ch : std::string_view{"ab-.#Z"}) {
    current.push_back(ch);
    generate_strings(values, current, remaining - 1);
    current.pop_back();
  }
}

TEST(PropertyTest, CompositeSegmentsMatchAnIndependentReference)
{
  std::vector<std::string> segments;
  std::string current;
  generate_strings(segments, current, 5);

  for (const auto delimiter : {std::string_view{"-"}, std::string_view{"."}, std::string_view{"--"}}) {
    for (const auto limit : {2U, 5U}) {
      path_to_regex::matcher_options options;
      options.syntax = path_to_regex::pattern_syntax::url_path;
      options.constraint_segment_limit = limit;
      const auto matcher = path_to_regex::match("/:left" + std::string{delimiter} + ":right(.+)#Z", options);
      for (const auto& segment : segments) {
        SCOPED_TRACE("Delimiter: " + std::string{delimiter} + ", segment: " + segment);
        const auto expected = reference_match(segment, delimiter, "#Z", limit);
        const auto path = '/' + segment;
        path_to_regex::matcher::view_result actual;
        EXPECT_EQ(matcher.match(path, actual), expected.has_value());
        if (!expected) continue;
        EXPECT_EQ(actual.find("left"), expected->first);
        EXPECT_EQ(actual.find("right"), expected->second);
      }
    }
  }
}

} // namespace
