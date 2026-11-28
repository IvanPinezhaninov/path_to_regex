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

} // namespace

GTEST_API_ int main(int argc, char** argv)
{
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
