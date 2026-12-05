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

#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace {

path_to_regex::matcher_options url_options()
{
  path_to_regex::matcher_options options;
  options.syntax = path_to_regex::pattern_syntax::url_path;
  return options;
}

TEST(UrlValidationTest, RejectsMalformedPatterns)
{
  const std::vector<std::string_view> patterns{
      "/a//b",
      "/prefix:",
      "/x//",
      "//",
      "/a/*rest/b",
      "/:id/:id",
      "/:id/*id",
      "/:value(",
      "/:value()",
      "/:value(*)",
      "/::name",
      "/*",
      "/{/:value}",
      "/file{.:ext}",
      "/foo?",
      "/files{/*rest}",
      "/files{/:name}tail",
      "/foo*bar",
      "/:first:second",
      "/file.:ext?",
      "/:id-:id",
      "/files{/:name",
      "/files{:name}",
      "/files{/one/two}",
      "/files{/literal}",
      "/files{/:first{/:second}}",
      "/files/:name}",
  };

  for (const auto pattern : patterns) {
    SCOPED_TRACE("Pattern: " + std::string{pattern});
    EXPECT_THROW(static_cast<void>(path_to_regex::match(pattern, url_options())), std::invalid_argument);
  }

  EXPECT_NO_THROW(static_cast<void>(path_to_regex::match("/items{/:id(\\d+)}", url_options())));
}

TEST(UrlValidationTest, RejectsUnsupportedRegularExpressions)
{
  EXPECT_THROW(static_cast<void>(path_to_regex::match(R"(/:value(([a-z]+)\1))", url_options())), std::invalid_argument);
  EXPECT_THROW(static_cast<void>(path_to_regex::match("/:value(foo(?=bar))", url_options())), std::invalid_argument);
}

TEST(UrlValidationTest, RejectsEmptyPathSegments)
{
  const auto matcher = path_to_regex::match("/:first/:second", url_options());
  EXPECT_FALSE(matcher("//second").matched);
  EXPECT_FALSE(matcher("/first//").matched);
}

TEST(UrlValidationTest, ValidatesPathsBeforeLiteralPrefixMatches)
{
  auto options = url_options();
  options.mode = path_to_regex::match_mode::prefix;
  const auto route = path_to_regex::match("/api", options);
  path_to_regex::matcher::view_result result;

  EXPECT_TRUE(route.match("/api/users", result));
  EXPECT_FALSE(route.match("/api//users", result));

  std::string too_many_segments{"/api"};
  for (std::size_t i = 0; i < 64; ++i)
    too_many_segments += "/x";
  EXPECT_FALSE(route.match(too_many_segments, result));
}

} // namespace
