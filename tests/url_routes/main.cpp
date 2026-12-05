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
#include <re2/re2.h>

#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace {

using parameter = std::pair<std::string_view, std::string_view>;

struct RouteCase {
  std::string_view pattern;
  std::string_view path;
  bool matched;
  std::vector<parameter> parameters;
};

void PrintTo(const RouteCase& test, std::ostream* stream)
{
  *stream << test.pattern << " ~ " << test.path;
}

path_to_regex::matcher_options url_options()
{
  path_to_regex::matcher_options options;
  options.syntax = path_to_regex::pattern_syntax::url_path;
  return options;
}

void expect_route(const RouteCase& test)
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

TEST(UrlRouteTest, SupportsPrefixMatching)
{
  auto options = url_options();
  options.mode = path_to_regex::match_mode::prefix;

  const auto literal = path_to_regex::match("/api", options);
  EXPECT_TRUE(literal("/api").matched);
  EXPECT_TRUE(literal("/api/users/42").matched);
  EXPECT_FALSE(literal("/application").matched);

  const auto dynamic = path_to_regex::match("/api/:tenant", options);
  const auto result = dynamic("/api/acme/users/42");
  ASSERT_TRUE(result.matched);
  EXPECT_EQ(result.params.at("tenant"), "acme");
}

TEST(UrlRouteTest, StrictPrefixChecksTheSlashOnlyAtTheEndOfTheMatchedPath)
{
  auto options = url_options();
  options.mode = path_to_regex::match_mode::prefix;
  options.trailing_slash = path_to_regex::trailing_slash_policy::strict;

  for (const auto pattern : {"/api", "/:tenant"}) {
    SCOPED_TRACE(pattern);
    const auto bare = path_to_regex::match(pattern, options);
    const auto slash = path_to_regex::match(std::string{pattern} + "/", options);
    EXPECT_TRUE(bare("/api").matched);
    EXPECT_FALSE(bare("/api/").matched);
    EXPECT_FALSE(slash("/api").matched);
    EXPECT_TRUE(slash("/api/").matched);
    for (const auto child : {"/api/items", "/api/items/"}) {
      EXPECT_TRUE(bare(child).matched);
      EXPECT_TRUE(slash(child).matched);
    }
  }

  EXPECT_TRUE(path_to_regex::match("/", options)("/api/").matched);
  const auto wildcard = path_to_regex::match("/api/*rest", options);
  EXPECT_TRUE(wildcard("/api/a/b").matched);
  EXPECT_FALSE(wildcard("/api/a/b/").matched);
  const auto optional = path_to_regex::match("/api{/:item}", options);
  const auto child = optional("/api/a/b/");
  ASSERT_TRUE(child.matched);
  EXPECT_EQ(child.params.at("item"), "a");
}

TEST(UrlRouteTest, AppliesTrailingSlashPolicies)
{
  auto options = url_options();
  options.trailing_slash = path_to_regex::trailing_slash_policy::strict;

  const auto without_slash = path_to_regex::match("/users", options);
  EXPECT_TRUE(without_slash("/users").matched);
  EXPECT_FALSE(without_slash("/users/").matched);

  const auto with_slash = path_to_regex::match("/users/", options);
  EXPECT_FALSE(with_slash("/users").matched);
  EXPECT_TRUE(with_slash("/users/").matched);

  options.trailing_slash = path_to_regex::trailing_slash_policy::ignore;
  const auto ignored = path_to_regex::match("/users/", options);
  EXPECT_TRUE(ignored("/users").matched);
  EXPECT_TRUE(ignored("/users/").matched);
}

TEST(UrlRouteTest, NormalizesPatterns)
{
  const auto options = url_options();
  const auto normalized = path_to_regex::match("users/:id", options);
  EXPECT_EQ(normalized.pattern(), "/users/:id");
  EXPECT_TRUE(normalized("/users/42").matched);
  EXPECT_FALSE(normalized("users/42").matched);
  EXPECT_FALSE(normalized("").matched);
}

TEST(UrlRouteTest, LimitsGenericConstraintInput)
{
  auto options = url_options();
  options.constraint_segment_limit = 4;

  const auto generic = path_to_regex::match("/:value([a-z]+)", options);
  EXPECT_TRUE(generic("/abcd").matched);
  EXPECT_FALSE(generic("/abcde").matched);

  const auto optimized = path_to_regex::match("/:value(\\d+)", options);
  EXPECT_TRUE(optimized("/12345").matched);

  const auto bounded = path_to_regex::match("/:value(\\d{5})", options);
  EXPECT_FALSE(bounded("/12345").matched);

  const auto ambiguous = path_to_regex::match("/:a-:b(.+)", options);
  const auto split = ambiguous("/a-b-c-d");
  ASSERT_TRUE(split.matched);
  EXPECT_EQ(split.params.at("a"), "a-b");
  EXPECT_EQ(split.params.at("b"), "c-d");

  const auto composite = path_to_regex::match("/:first([a-z]+)-:second([a-z]+)", options);
  EXPECT_TRUE(composite("/abcd-efgh").matched);
  EXPECT_FALSE(composite("/abcde-efgh").matched);
}

TEST(UrlRouteTest, OmitsMissingOptionalParameters)
{
  const auto matcher = path_to_regex::match("/:locale?/users/:id{/:detail}", url_options());
  path_to_regex::matcher::view_result result;

  ASSERT_TRUE(matcher.match("/users/42", result));
  ASSERT_EQ(result.size(), 1U);
  EXPECT_EQ(result.find("locale"), std::nullopt);
  EXPECT_EQ(result.find("id"), "42");
  EXPECT_EQ(result.find("detail"), std::nullopt);

  ASSERT_TRUE(matcher.match("/en/users/42/full", result));
  ASSERT_EQ(result.size(), 3U);
  EXPECT_EQ(result.find("locale"), "en");
  EXPECT_EQ(result.find("id"), "42");
  EXPECT_EQ(result.find("detail"), "full");
}

TEST(UrlRouteTest, ExposesRouterIndexMetadata)
{
  const auto matcher = path_to_regex::match("api/:tenant/users/:id{/:detail}", url_options());
  EXPECT_EQ(matcher.source(), "/api/:tenant/users/:id{/:detail}");
  EXPECT_EQ(matcher.indexable_segment_count(), 4U);
  EXPECT_EQ(matcher.indexable_literal(0), "api");
  EXPECT_EQ(matcher.indexable_literal(1), std::nullopt);
  EXPECT_EQ(matcher.indexable_literal(2), "users");
  EXPECT_EQ(matcher.indexable_literal(3), std::nullopt);
  EXPECT_EQ(matcher.indexable_literal(4), std::nullopt);

  const auto wildcard = path_to_regex::match("/assets/*path", url_options());
  EXPECT_EQ(wildcard.indexable_segment_count(), 1U);
  EXPECT_EQ(wildcard.indexable_literal(0), "assets");

  const auto optional = path_to_regex::match("/:locale?/users", url_options());
  EXPECT_EQ(optional.indexable_segment_count(), 0U);
}

TEST(UrlRouteTest, ReconsidersEarlierDelimitersForConstrainedSegments)
{
  const auto route = path_to_regex::match("/:left-:middle(^x$)-:right", url_options());
  path_to_regex::matcher::parameters params;
  ASSERT_TRUE(route.match(path_to_regex::url_path_view{"/a-b-x-c"}, params));
  EXPECT_EQ(params.find("left"), "a-b");
  EXPECT_EQ(params.find("middle"), "x");
  EXPECT_EQ(params.find("right"), "c");
}

TEST(UrlRouteTest, NumericBoundsAgreeWithRe2)
{
  for (const auto expression : {"[0-9]{2}", "[0-9]{02}", "\\d{1,02}", "[0-9]{1,1000}", "[0-9]{1001}", "[0-9]{2,1}"}) {
    SCOPED_TRACE(expression);
    re2::RE2::Options options;
    options.set_log_errors(false);
    const re2::RE2 reference{expression, options};
    const auto pattern = std::string{"/:id("} + expression + ")";
    if (!reference.ok()) {
      EXPECT_THROW((void)path_to_regex::match(pattern, url_options()), std::invalid_argument);
      continue;
    }
    const auto route = path_to_regex::match(pattern, url_options());
    for (const auto value : {"4", "42", "4{02}", "abc"})
      EXPECT_EQ(route(std::string{"/"} + value).matched, re2::RE2::FullMatch(value, reference));
  }
}

TEST(UrlRouteTest, EnforcesSegmentAndCaptureCapacities)
{
  std::string pattern, path;
  for (std::size_t i = 0; i < path_to_regex::url_path_view::capacity; ++i) {
    pattern += i < path_to_regex::matcher::parameters::capacity ? "/:p" + std::to_string(i) : "/x";
    path += "/x";
  }
  const auto route = path_to_regex::match(pattern, url_options());
  path_to_regex::matcher::parameters output;
  ASSERT_TRUE(route.match(path_to_regex::url_path_view{path}, output));
  EXPECT_EQ(output.size(), path_to_regex::matcher::parameters::capacity);
  for (std::size_t i = 0; i < route.indexable_segment_count(); ++i)
    if (const auto literal = route.indexable_literal(i)) EXPECT_EQ(*literal, "x");
  EXPECT_THROW((void)path_to_regex::match(pattern + "/x", url_options()), std::invalid_argument);
  EXPECT_THROW((void)path_to_regex::match("/:extra" + pattern.substr(0, pattern.rfind('/')), url_options()),
               std::invalid_argument);
  EXPECT_FALSE(route.match(path_to_regex::url_path_view{path + "/x"}, output));
  EXPECT_FALSE(output.matched());
  EXPECT_TRUE(output.empty());
  EXPECT_THROW((void)output.at("p0"), std::out_of_range);
}

class UrlRouteCases : public testing::TestWithParam<RouteCase> {};
TEST_P(UrlRouteCases, Matches)
{
  expect_route(GetParam());
}

INSTANTIATE_TEST_SUITE_P(
    Routes, UrlRouteCases,
    testing::ValuesIn(std::vector<RouteCase>{
        {"", "/", true, {}},
        {"/users/:id([^/]+)", "/users/42", true, {{"id", "42"}}},
        {"/users{/:id([^//]+)}", "/users", true, {}},
        {"/users{/:id([^//]+)}", "/users/42", true, {{"id", "42"}}},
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
        {"/", "/", true, {}},
        {"/", "/x", false, {}},
        {"/foo", "/", false, {}},
        {"/foo", "/foo", true, {}},
        {"/foo/", "/foo", true, {}},
        {"/foo/", "/foo/", true, {}},
        {"/foo", "/foo/bar", false, {}},
        {"/a%2Fb", "/a%2Fb", true, {}},
        {"/:foo", "/", false, {}},
        {"/:foo", "/x/", true, {{"foo", "x"}}},
        {"/:foo", "/x/y", false, {}},
        {"/:foo/:bar", "/x", false, {}},
        {"/:foo/:bar", "/x/y/", true, {{"foo", "x"}, {"bar", "y"}}},
        {"/:foo/:bar", "/x/y/z", false, {}},
        {"/foo/:bar", "/foo/y", true, {{"bar", "y"}}},
        {"/:foo/bar", "/x/bar", true, {{"foo", "x"}}},
        {"/:scope/:id", "/api/42", true, {{"scope", "api"}, {"id", "42"}}},
        {"/:name.:ext", "/archive.tar", true, {{"name", "archive"}, {"ext", "tar"}}},
        {"/:name.:ext", "/archive", false, {}},
        {"/download/:name.:ext", "/download/archive.zip", true, {{"name", "archive"}, {"ext", "zip"}}},
        {"/download/file.:ext", "/download/file.zip", true, {{"ext", "zip"}}},
        {"/download/:name.json", "/download/.json", false, {}},
        {"/users/:id?", "/users/7/extra", false, {}},
        {"/:first?/:second?/:required", "/value", true, {{"required", "value"}}},
        {"/:first?/:second?/:required",
         "/one/two/value",
         true,
         {{"first", "one"}, {"second", "two"}, {"required", "value"}}},
        {"/download/:serverName/:mediaId{/:fileName}",
         "/download/example.org/abc",
         true,
         {{"serverName", "example.org"}, {"mediaId", "abc"}}},
        {"/download/:serverName/:mediaId{/:fileName}",
         "/download/example.org/abc/photo.jpg",
         true,
         {{"serverName", "example.org"}, {"mediaId", "abc"}, {"fileName", "photo.jpg"}}},
        {"/download/:serverName/:mediaId{/:fileName}", "/download/example.org/abc/a/b", false, {}},
        {"/items{/:id([0-9]{2})}", "/items/4", false, {}},
        {"/*path", "/", false, {}},
        {"/*path", "/x", true, {{"path", "x"}}},
        {"/*path", "/x/", true, {{"path", "x"}}},
        {"/files/*path", "/files/a", true, {{"path", "a"}}},
        {"/files/*path", "/files/a/b.txt", true, {{"path", "a/b.txt"}}},
        {"/:value(\\d{3})", "/1", false, {}},
        {"/:value([0-9]+)", "/12345", true, {{"value", "12345"}}},
        {"/:value([0-9]+)", "/12a", false, {}},
        {"/:value([0-9a-fA-F]+)", "/xyz", false, {}},
        {"/:value(uuid)", "/123e4567e89b12d3a456426614174000", false, {}},
        {"/:value(open|closed|pending)", "/other", false, {}},
        {"/:value([a-z]{2}[0-9]{2})", "/ab12", true, {{"value", "ab12"}}},
        {"/v:version([0-9]+)", "/v12", true, {{"version", "12"}}},
        {"/v:version([0-9]+)", "/vnext", false, {}},
        {"/:name([a-z]+)-:id([0-9]+)", "/item-other", false, {}},
        {"/:lang?", "/", true, {}},
        {"/:a(.*)-:b", "/-x", false, {}},
        {"/:a(^[a-z]+$)-:b", "/abc-x", true, {{"a", "abc"}, {"b", "x"}}},
        {"/:a(.*)-:b", "/a-b-c", true, {{"a", "a"}, {"b", "b-c"}}},
        {"/:a", "/x//", false, {}},
    }));

} // namespace
