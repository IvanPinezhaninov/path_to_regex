/******************************************************************************
**
** Copyright (C) 2025 Ivan Pinezhaninov <ivan.pinezhaninov@gmail.com>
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

namespace {

struct TestCase {
  std::string path;
  std::string testPath;
  bool matched = false;
  std::unordered_map<std::string, std::string> params;
  path_to_regex::case_sensitivity sensitivity = path_to_regex::case_sensitivity::case_sensitive;
};

std::ostream& operator<<(std::ostream& os, const TestCase& tc)
{
  os << "{ path: \"" << tc.path << "\", " << "testPath: \"" << tc.testPath << "\", " << "matched: " << std::boolalpha
     << tc.matched << ", " << "params: {";
  for (const auto& [key, value] : tc.params)
    os << "\"" << key << "\": \"" << value << "\", ";
  if (!tc.params.empty()) os.seekp(-2, std::ios_base::end);
  os << "} }";
  return os;
}

class Test : public ::testing::TestWithParam<TestCase> {};

TEST_P(Test, Test)
{
  const auto& test = GetParam();

  auto matcher = path_to_regex::match(test.path, test.sensitivity);
  auto [matched, params] = matcher(test.testPath);
  SCOPED_TRACE("Path: " + test.path + ", test path: " + test.testPath + ", matcher pattern: " + matcher.pattern());
  EXPECT_EQ(matched, test.matched);
  EXPECT_EQ(params, test.params);
}

// clang-format off
INSTANTIATE_TEST_SUITE_P(Tests, Test, ::testing::Values(
  TestCase{"", "", true, {}},
  TestCase{"", "/", true, {}},
  TestCase{"", "/foo", false, {}},
  TestCase{"/", "", true, {}},
  TestCase{"/", "/", true, {}},
  TestCase{"/", "/foo", false, {}},

  TestCase{"/foo", "/", false, {}},
  TestCase{"/foo", "/foo", true, {}},
  TestCase{"/foo", "/foo/", true, {}},
  TestCase{"/foo", "/bar", false, {}},
  TestCase{"/foo", "/foo/bar", false, {}},

  TestCase{"/foo/", "/", false, {}},
  TestCase{"/foo/", "/foo", true, {}},
  TestCase{"/foo/", "/foo/", true, {}},
  TestCase{"/foo/", "/bar", false, {}},
  TestCase{"/foo/", "/foo/bar", false, {}},

  TestCase{"/:foo", "/", false, {}},
  TestCase{"/:foo", "/x", true, {{"foo", "x"}}},
  TestCase{"/:foo", "/x/", true, {{"foo", "x"}}},
  TestCase{"/:foo", "/x/y", false, {}},

  TestCase{"/:foo/", "/", false, {}},
  TestCase{"/:foo/", "/x", true, {{"foo", "x"}}},
  TestCase{"/:foo/", "/x/", true, {{"foo", "x"}}},
  TestCase{"/:foo/", "/x/y", false, {}},

  TestCase{"/:foo(\\d{3})/", "/x", false, {}},
  TestCase{"/:foo(\\d{3})/", "/1", false, {}},
  TestCase{"/:foo(\\d{3})/", "/111", true, {{"foo", "111"}}},
  TestCase{"/:foo(\\d{3})/", "/111/", true, {{"foo", "111"}}},

  TestCase{"/:foo/:bar", "/x", false, {}},
  TestCase{"/:foo/:bar", "/x/y", true, {{"foo", "x"}, {"bar", "y"}}},
  TestCase{"/:foo/:bar", "/x/y/", true, {{"foo", "x"}, {"bar", "y"}}},
  TestCase{"/:foo.:bar", "/x.y", true, {{"foo", "x"}, {"bar", "y"}}},
  TestCase{"/:foo.:bar", "/x.y", true, {{"foo", "x"}, {"bar", "y"}}},
  TestCase{"/:foo/:bar", "/x/y/z", false, {}},

  TestCase{"/:foo/:bar/", "/x", false, {}},
  TestCase{"/:foo/:bar/", "/x/y", true, {{"foo", "x"}, {"bar", "y"}}},
  TestCase{"/:foo/:bar/", "/x/y/", true, {{"foo", "x"}, {"bar", "y"}}},
  TestCase{"/:foo.:bar/", "/x.y", true, {{"foo", "x"}, {"bar", "y"}}},
  TestCase{"/:foo.:bar/", "/x.y", true, {{"foo", "x"}, {"bar", "y"}}},
  TestCase{"/:foo/:bar/", "/x/y/z", false, {}},

  TestCase{"/foo/:bar", "/foo", false, {}},
  TestCase{"/foo/:bar", "/foo/y", true, {{"bar", "y"}}},
  TestCase{"/foo/:bar", "/foo/y/", true, {{"bar", "y"}}},
  TestCase{"/foo.:bar", "/foo.y", true, {{"bar", "y"}}},
  TestCase{"/foo.:bar", "/foo.y/", true, {{"bar", "y"}}},
  TestCase{"/foo/:bar", "/foo/y/z", false, {}},

  TestCase{"/foo/:bar/", "/foo", false, {}},
  TestCase{"/foo/:bar/", "/foo/y", true, {{"bar", "y"}}},
  TestCase{"/foo/:bar/", "/foo/y/", true, {{"bar", "y"}}},
  TestCase{"/foo.:bar/", "/foo.y", true, {{"bar", "y"}}},
  TestCase{"/foo.:bar/", "/foo.y/", true, {{"bar", "y"}}},
  TestCase{"/foo/:bar/", "/foo/y/z", false, {}},

  TestCase{"/:foo/bar", "/x", false, {}},
  TestCase{"/:foo/bar", "/x/bar", true, {{"foo", "x"}}},
  TestCase{"/:foo/bar", "/x/bar/", true, {{"foo", "x"}}},
  TestCase{"/:foo.bar", "/x.bar", true, {{"foo", "x"}}},
  TestCase{"/:foo.bar", "/x.bar/", true, {{"foo", "x"}}},
  TestCase{"/:foo/bar", "/x/bar/z", false, {}},

  TestCase{"/:foo/bar/", "/x", false, {}},
  TestCase{"/:foo/bar/", "/x/bar", true, {{"foo", "x"}}},
  TestCase{"/:foo/bar/", "/x/bar/", true, {{"foo", "x"}}},
  TestCase{"/:foo.bar/", "/x.bar", true, {{"foo", "x"}}},
  TestCase{"/:foo.bar/", "/x.bar/", true, {{"foo", "x"}}},
  TestCase{"/:foo/bar/", "/x/bar/z", false, {}},

  TestCase{"{}", "", true, {}},
  TestCase{"{}", "/", true, {}},
  TestCase{"{}", "/foo", false, {}},
  TestCase{"{/}", "", true, {}},
  TestCase{"{/}", "/", true, {}},
  TestCase{"{/}", "/foo", false, {}},

  TestCase{"{/foo}", "/", true, {}},
  TestCase{"{/foo}", "/foo", true, {}},
  TestCase{"{/foo}", "/foo/", true, {}},
  TestCase{"{/foo}", "/bar", false, {}},
  TestCase{"{/foo}", "/foo/bar", false, {}},

  TestCase{"{/foo}/", "/", true, {}},
  TestCase{"{/foo}/", "/foo", true, {}},
  TestCase{"{/foo}/", "/foo/", true, {}},
  TestCase{"{/foo}/", "/bar", false, {}},
  TestCase{"{/foo}/", "/foo/bar", false, {}},

  TestCase{"{/:foo}", "", true, {{"foo", ""}}},
  TestCase{"{/:foo}", "/x", true, {{"foo", "x"}}},
  TestCase{"{/:foo}", "/x/", true, {{"foo", "x"}}},
  TestCase{"{/:foo}", "/x/y", false, {}},

  TestCase{"{/:foo}/", "", true, {{"foo", ""}}},
  TestCase{"{/:foo}/", "/x", true, {{"foo", "x"}}},
  TestCase{"{/:foo}/", "/x/", true, {{"foo", "x"}}},
  TestCase{"{/:foo}/", "/x/y", false, {}},

  TestCase{"{/:foo}/:bar", "", false, {}},
  TestCase{"{/:foo}/:bar", "/y", true, {{"foo", ""}, {"bar", "y"}}},
  TestCase{"{/:foo}/:bar", "/y/", true, {{"foo", ""}, {"bar", "y"}}},
  TestCase{"{/:foo}/:bar", "/x/y", true, {{"foo", "x"}, {"bar", "y"}}},
  TestCase{"{/:foo}/:bar", "/x/y/", true, {{"foo", "x"}, {"bar", "y"}}},
  TestCase{"{/:foo/}:bar", "/x/y/z", false, {}},

  TestCase{"{/:foo}/:bar/", "", false, {}},
  TestCase{"{/:foo}/:bar/", "/y", true, {{"foo", ""}, {"bar", "y"}}},
  TestCase{"{/:foo}/:bar/", "/y/", true, {{"foo", ""}, {"bar", "y"}}},
  TestCase{"{/:foo}/:bar/", "/x/y", true, {{"foo", "x"}, {"bar", "y"}}},
  TestCase{"{/:foo}/:bar/", "/x/y/", true, {{"foo", "x"}, {"bar", "y"}}},
  TestCase{"{/:foo/}:bar/", "/x/y/z", false, {}},

  TestCase{"/:foo{/:bar}", "", false, {}},
  TestCase{"/:foo{/:bar}", "/x", true, {{"foo", "x"}, {"bar", ""}}},
  TestCase{"/:foo{/:bar}", "/x/", true, {{"foo", "x"}, {"bar", ""}}},
  TestCase{"/:foo{/:bar}", "/x/y", true, {{"foo", "x"}, {"bar", "y"}}},
  TestCase{"/:foo{/:bar}", "/x/y/", true, {{"foo", "x"}, {"bar", "y"}}},
  TestCase{"/:foo{/:bar}", "/x/y/z", false, {}},

  TestCase{"/:foo{/:bar}/", "", false, {}},
  TestCase{"/:foo{/:bar}/", "/x", true, {{"foo", "x"}, {"bar", ""}}},
  TestCase{"/:foo{/:bar}/", "/x/", true, {{"foo", "x"}, {"bar", ""}}},
  TestCase{"/:foo{/:bar}/", "/x/y", true, {{"foo", "x"}, {"bar", "y"}}},
  TestCase{"/:foo{/:bar}/", "/x/y/", true, {{"foo", "x"}, {"bar", "y"}}},
  TestCase{"/:foo{/:bar}/", "/x/y/z", false, {}},

  TestCase{"/*foo", "", false, {}},
  TestCase{"/*foo", "/", false, {}},
  TestCase{"/*foo", "/x", true, {{"foo", "x"}}},
  TestCase{"/*foo", "/x/", true, {{"foo", "x"}}},
  TestCase{"/*foo", "/x/y", true, {{"foo", "x/y"}}},
  TestCase{"/*foo", "/x/y/", true, {{"foo", "x/y"}}},

  TestCase{"/foo/*bar", "", false, {}},
  TestCase{"/foo/*bar", "/", false, {}},
  TestCase{"/foo/*bar", "/x", false, {}},
  TestCase{"/foo/*bar", "/foo/x", true, {{"bar", "x"}}},
  TestCase{"/foo/*bar", "/foo/x/", true, {{"bar", "x"}}},
  TestCase{"/foo/*bar", "/foo/x/y", true, {{"bar", "x/y"}}},
  TestCase{"/foo/*bar", "/foo/x/y/", true, {{"bar", "x/y"}}},

  TestCase{"/:foo/*bar", "", false, {}},
  TestCase{"/:foo/*bar", "/", false, {}},
  TestCase{"/:foo/*bar", "/x", false, {}},
  TestCase{"/:foo/*bar", "/x/y", true, {{"foo", "x"}, {"bar", "y"}}},
  TestCase{"/:foo/*bar", "/x/y/", true, {{"foo", "x"}, {"bar", "y"}}},
  TestCase{"/:foo/*bar", "/x/y/z", true, {{"foo", "x"}, {"bar", "y/z"}}},
  TestCase{"/:foo/*bar", "/x/y/z/", true, {{"foo", "x"}, {"bar", "y/z"}}},

  TestCase{"/café", "/café", true, {}},
  TestCase{"/café", "/café/", true, {}},
  TestCase{"/café", "/caf%C3%A9", true, {}},
  TestCase{"/café", "/caf%C3%A9/", true, {}},
  TestCase{"/caf%C3%A9", "/café", true, {}},
  TestCase{"/caf%C3%A9", "/café/", true, {}},
  TestCase{"/a%2Fb", "/a%2Fb", true, {}},

  TestCase{"/:café", "/x", true, {{"café", "x"}}},
  TestCase{"/:café", "/x/", true, {{"café", "x"}}},
  TestCase{"/:caf%C3%A9", "/x", true, {{"café", "x"}}},
  TestCase{"/:caf%C3%A9", "/x/", true, {{"café", "x"}}},
  TestCase{"/:foo", "/a%2Fb", true, {{"foo", "a/b"}}},

  TestCase{"/;,:@&=+$-_.!~*()", "/;,:@&=+$-_.!~*()", true, {}},
  TestCase{"/:foo", "/;,:@&=+$-_.!~*()", true, {{"foo", ";,:@&=+$-_.!~*()"}}},
  TestCase{"/:foo", "/param%2523", true, {{"foo", "param%23"}}},

  TestCase{"C:\\foo", "C:\\", false, {}},
  TestCase{"C:\\foo", "C:\\foo", true, {}},
  TestCase{"C:\\foo", "C:\\foo\\", true, {}},
  TestCase{"C:\\foo", "C:\\bar", false, {}},
  TestCase{"C:\\foo", "C:\\foo\\bar", false, {}},

  TestCase{"C:\\:foo", "C:\\", false, {}},
  TestCase{"C:\\:foo", "C:\\x", true, {{"foo", "x"}}},
  TestCase{"C:\\:foo", "C:\\x\\", true, {{"foo", "x"}}},
  TestCase{"C:\\:foo", "C:\\x\\y", false, {}},

  TestCase{"C:\\:foo\\", "C:\\", false, {}},
  TestCase{"C:\\:foo\\", "C:\\x", true, {{"foo", "x"}}},
  TestCase{"C:\\:foo\\", "C:\\x\\", true, {{"foo", "x"}}},
  TestCase{"C:\\:foo\\", "C:\\x\\y", false, {}},

  TestCase{"/foo", "/FOO", false, {}, path_to_regex::case_sensitivity::case_sensitive},
  TestCase{"/foo", "/FOO", true, {}, path_to_regex::case_sensitivity::case_insensitive},
  TestCase{"/foo/bar", "/FOO/BAR", false, {}, path_to_regex::case_sensitivity::case_sensitive},
  TestCase{"/foo/bar", "/FOO/BAR", true, {}, path_to_regex::case_sensitivity::case_insensitive}
));
// clang-format on

TEST(MatcherTest, KeepsNestedConstraintGroupsOutOfParameterIndexes)
{
  const auto matcher = path_to_regex::match("/:kind((foo|bar))-:id");

  const auto [matched, params] = matcher("/bar-7");

  ASSERT_TRUE(matched);
  EXPECT_EQ(params.at("kind"), "bar");
  EXPECT_EQ(params.at("id"), "7");
}

TEST(MatcherTest, SupportsOptionalCompleteSegments)
{
  const auto matcher = path_to_regex::match("/users/:id?");

  const auto withoutId = matcher("/users");
  const auto withId = matcher("/users/7");

  ASSERT_TRUE(withoutId.matched);
  EXPECT_EQ(withoutId.params.at("id"), "");
  ASSERT_TRUE(withId.matched);
  EXPECT_EQ(withId.params.at("id"), "7");
  EXPECT_FALSE(matcher("/users/7/extra").matched);
}

TEST(MatcherTest, ParsesQuantifiersInsideOptionalGroups)
{
  const auto matcher = path_to_regex::match("/items{/:id([0-9]{2})}");

  EXPECT_TRUE(matcher("/items").matched);
  EXPECT_TRUE(matcher("/items/42").matched);
  EXPECT_FALSE(matcher("/items/4").matched);
}

TEST(MatcherTest, RejectsAmbiguousOrDuplicateParameters)
{
  EXPECT_THROW(static_cast<void>(path_to_regex::match("/:id/:id")), std::invalid_argument);
  EXPECT_THROW(static_cast<void>(path_to_regex::match("/:first:second")), std::invalid_argument);
  EXPECT_THROW(static_cast<void>(path_to_regex::match("/:value(")), std::invalid_argument);
  EXPECT_THROW(static_cast<void>(path_to_regex::match("/:value()")), std::invalid_argument);
}

TEST(MatcherTest, ProvidesReusableNonOwningResults)
{
  const auto matcher = path_to_regex::match("/files/:name/*path");
  path_to_regex::matcher::view_result result;

  ASSERT_TRUE(matcher.match("/files/archive/a%2Fb.txt", result));
  EXPECT_TRUE(result.matched());
  ASSERT_EQ(result.size(), 2U);
  EXPECT_EQ(result.find("name"), "archive");
  EXPECT_EQ(result.find("path"), "a%2Fb.txt");

  EXPECT_FALSE(matcher.match("/other/archive/a.txt", result));
  EXPECT_FALSE(result.matched());
  EXPECT_TRUE(result.empty());
}

TEST(MatcherTest, UsesRe2ForGenericConstraints)
{
  const auto matcher = path_to_regex::match("/:value([a-z]+(-[a-z]+)*)");

  EXPECT_TRUE(matcher("/alpha-beta").matched);
  EXPECT_FALSE(matcher("/alpha-42").matched);
}

TEST(MatcherTest, RejectsExpressionsUnsupportedByRe2)
{
  EXPECT_THROW(static_cast<void>(path_to_regex::match(R"(/:value((a+)\1))")), std::invalid_argument);
}

TEST(MatcherTest, ReturnsOriginalSourcePattern)
{
  EXPECT_EQ(path_to_regex::match("/users/:id").pattern(), "/users/:id");
}

TEST(MatcherTest, LimitsTheNumberOfParameters)
{
  EXPECT_THROW(static_cast<void>(path_to_regex::match("/:a/:b/:c/:d/:e/:f/:g/:h/:i/:j/:k/:l/:m/:n/:o/:p/:q")),
               std::invalid_argument);
}

TEST(MatcherTest, SupportsPrefixRouteMatching)
{
  path_to_regex::matcher_options options;
  options.syntax = path_to_regex::pattern_syntax::url_path;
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

TEST(MatcherTest, AppliesTrailingSlashPolicies)
{
  path_to_regex::matcher_options options;
  options.syntax = path_to_regex::pattern_syntax::url_path;
  options.trailing_slash = path_to_regex::trailing_slash_policy::strict;

  const auto withoutSlash = path_to_regex::match("/users", options);
  EXPECT_TRUE(withoutSlash("/users").matched);
  EXPECT_FALSE(withoutSlash("/users/").matched);

  const auto withSlash = path_to_regex::match("/users/", options);
  EXPECT_FALSE(withSlash("/users").matched);
  EXPECT_TRUE(withSlash("/users/").matched);

  options.trailing_slash = path_to_regex::trailing_slash_policy::ignore;
  const auto ignored = path_to_regex::match("/users/", options);
  EXPECT_TRUE(ignored("/users").matched);
  EXPECT_TRUE(ignored("/users/").matched);
}

TEST(MatcherTest, NormalizesAndValidatesUrlRoutePatterns)
{
  path_to_regex::matcher_options options;
  options.syntax = path_to_regex::pattern_syntax::url_path;

  const auto normalized = path_to_regex::match("users/:id", options);
  EXPECT_EQ(normalized.pattern(), "/users/:id");
  EXPECT_TRUE(normalized("/users/42").matched);
  EXPECT_FALSE(normalized("users/42").matched);
  EXPECT_FALSE(normalized("").matched);

  EXPECT_THROW(static_cast<void>(path_to_regex::match("/broken//path", options)), std::invalid_argument);
  EXPECT_THROW(static_cast<void>(path_to_regex::match("/files/*path/more", options)), std::invalid_argument);
  EXPECT_THROW(static_cast<void>(path_to_regex::match("/:", options)), std::invalid_argument);
  EXPECT_THROW(static_cast<void>(path_to_regex::match("/?literal", options)), std::invalid_argument);
  EXPECT_THROW(static_cast<void>(path_to_regex::match("/literal?value", options)), std::invalid_argument);
  EXPECT_THROW(static_cast<void>(path_to_regex::match("/:id.part?", options)), std::invalid_argument);
  EXPECT_THROW(static_cast<void>(path_to_regex::match("/items{/one{/two}}", options)), std::invalid_argument);
}

TEST(MatcherTest, RejectsEmptySegmentsInUrlPaths)
{
  path_to_regex::matcher_options options;
  options.syntax = path_to_regex::pattern_syntax::url_path;

  const auto matcher = path_to_regex::match("/:first/:second", options);
  EXPECT_FALSE(matcher("//second").matched);
  EXPECT_FALSE(matcher("/first//").matched);
}

TEST(MatcherTest, LimitsGenericConstraintInput)
{
  path_to_regex::matcher_options options;
  options.syntax = path_to_regex::pattern_syntax::url_path;
  options.constraint_segment_limit = 4;

  const auto generic = path_to_regex::match("/:value([a-z]+)", options);
  EXPECT_TRUE(generic("/abcd").matched);
  EXPECT_FALSE(generic("/abcde").matched);

  const auto optimized = path_to_regex::match("/:value(\\d+)", options);
  EXPECT_TRUE(optimized("/12345").matched);

  const auto bounded = path_to_regex::match("/:value(\\d{5})", options);
  EXPECT_FALSE(bounded("/12345").matched);
}

TEST(MatcherTest, OmitsMissingOptionalUrlParameters)
{
  path_to_regex::matcher_options options;
  options.syntax = path_to_regex::pattern_syntax::url_path;

  const auto matcher = path_to_regex::match("/:locale?/users/:id{/:detail}", options);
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

TEST(MatcherTest, ExposesRouterIndexMetadata)
{
  path_to_regex::matcher_options options;
  options.syntax = path_to_regex::pattern_syntax::url_path;

  const auto matcher = path_to_regex::match("api/:tenant/users/:id{/:detail}", options);
  EXPECT_EQ(matcher.source(), "/api/:tenant/users/:id{/:detail}");
  EXPECT_EQ(matcher.indexable_segment_count(), 4U);
  EXPECT_EQ(matcher.indexable_literal(0), "api");
  EXPECT_EQ(matcher.indexable_literal(1), std::nullopt);
  EXPECT_EQ(matcher.indexable_literal(2), "users");
  EXPECT_EQ(matcher.indexable_literal(3), std::nullopt);
  EXPECT_EQ(matcher.indexable_literal(4), std::nullopt);

  const auto wildcard = path_to_regex::match("/assets/*path", options);
  EXPECT_EQ(wildcard.indexable_segment_count(), 1U);
  EXPECT_EQ(wildcard.indexable_literal(0), "assets");

  const auto optional = path_to_regex::match("/:locale?/users", options);
  EXPECT_EQ(optional.indexable_segment_count(), 0U);
}

} // namespace

GTEST_API_ int main(int argc, char** argv)
{
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
