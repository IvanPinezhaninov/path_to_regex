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

#include <string_view>
#include <utility>
#include <vector>

namespace {

using parameter = std::pair<std::string_view, std::string_view>;

struct route_case {
  std::string_view pattern;
  std::string_view path;
  bool matched;
  std::vector<parameter> parameters;
};

path_to_regex::matcher_options url_options()
{
  path_to_regex::matcher_options options;
  options.syntax = path_to_regex::pattern_syntax::url_path;
  return options;
}

void expect_route(const route_case& test)
{
  SCOPED_TRACE("Pattern: " + std::string{test.pattern} + ", path: " + std::string{test.path});
  const auto route = path_to_regex::match(test.pattern, url_options());
  path_to_regex::matcher::view_result result;

  EXPECT_EQ(route.match(test.path, result), test.matched);
  ASSERT_EQ(result.size(), test.parameters.size());

  auto actual = result.begin();
  for (const auto& [name, value] : test.parameters) {
    EXPECT_EQ(actual->name, name);
    EXPECT_EQ(actual->value, value);
    ++actual;
  }
}

TEST(UrlRouteCompatibilityTest, MatchesRouteCorpus)
{
  const std::vector<route_case> tests{
      {"", "/", true, {}},
      {"foo/bar", "/foo/bar", true, {}},
      {"/foo", "/foo/", true, {}},
      {"/foo", "/FOO", false, {}},
      {"/caf\xC3\xA9", "/caf\xC3\xA9", true, {}},
      {"/a%2Fb", "/a/b", false, {}},
      {"/:foo", "/x", true, {{"foo", "x"}}},
      {"/:foo/:bar", "/x/y", true, {{"foo", "x"}, {"bar", "y"}}},
      {"/:foo", "/a%2Fb", true, {{"foo", "a%2Fb"}}},
      {"/:name.:ext", "/archive.tar.gz", true, {{"name", "archive"}, {"ext", "tar.gz"}}},
      {"/:name.:ext", "/.hidden", false, {}},
      {"/download/:name.json", "/download/report.json", true, {{"name", "report"}}},
      {"/v:version", "/v2", true, {{"version", "2"}}},
      {"/:first-:second-:third", "/a-b-c", true, {{"first", "a"}, {"second", "b"}, {"third", "c"}}},
      {"/users/:id?", "/users", true, {}},
      {"/users/:id?", "/users/7", true, {{"id", "7"}}},
      {"/:locale?/users/:id", "/users/7", true, {{"id", "7"}}},
      {"/:locale?/users/:id", "/en/users/7", true, {{"locale", "en"}, {"id", "7"}}},
      {"/:first?/:second?/:required", "/one/value", true, {{"first", "one"}, {"required", "value"}}},
      {"/rooms/:roomId/state/:eventType{/:stateKey}",
       "/rooms/room/state/topic",
       true,
       {{"roomId", "room"}, {"eventType", "topic"}}},
      {"/rooms/:roomId/state/:eventType{/:stateKey}",
       "/rooms/room/state/topic/name",
       true,
       {{"roomId", "room"}, {"eventType", "topic"}, {"stateKey", "name"}}},
      {"/items{/:id([0-9]{2})}", "/items", true, {}},
      {"/items{/:id([0-9]{2})}", "/items/42", true, {{"id", "42"}}},
      {"/*path", "/x/y", true, {{"path", "x/y"}}},
      {"/files/*path", "/files", false, {}},
      {"/:bucket/*path", "/images/icons/a.svg", true, {{"bucket", "images"}, {"path", "icons/a.svg"}}},
      {"/:value(\\d{3})", "/111", true, {{"value", "111"}}},
      {"/:value([0-9a-fA-F]+)", "/01aB", true, {{"value", "01aB"}}},
      {"/:value(uuid)",
       "/123e4567-e89b-12d3-a456-426614174000",
       true,
       {{"value", "123e4567-e89b-12d3-a456-426614174000"}}},
      {"/:value(open|closed|pending)", "/closed", true, {{"value", "closed"}}},
      {"/:value([a-z]{2}[0-9]{2})", "/AB12", false, {}},
      {"/:name([a-z]+)-:id([0-9]+)", "/item-42", true, {{"name", "item"}, {"id", "42"}}},
      {"/:kind((foo|bar))-:id", "/bar-7", true, {{"kind", "bar"}, {"id", "7"}}},
  };

  for (const auto& test : tests)
    expect_route(test);
}

TEST(UrlRouteCompatibilityTest, RejectsMalformedRouteCorpus)
{
  const std::vector<std::string_view> patterns{
      "/a//b",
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

TEST(UrlRouteCompatibilityTest, RejectsUnsupportedRegularExpressions)
{
  EXPECT_THROW(static_cast<void>(path_to_regex::match(R"(/:value(([a-z]+)\1))", url_options())), std::invalid_argument);
  EXPECT_THROW(static_cast<void>(path_to_regex::match("/:value(foo(?=bar))", url_options())), std::invalid_argument);
}

} // namespace
