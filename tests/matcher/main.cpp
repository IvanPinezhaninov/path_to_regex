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

namespace {

TEST(MatcherTest, OwnsAndDecodesParameterValuesExactlyOnce)
{
  const auto result = path_to_regex::match("/:first/:second")(std::string{"/a%2Fb/param%2523"});

  ASSERT_TRUE(result.matched);
  EXPECT_EQ(result.params.at("first"), "a/b");
  EXPECT_EQ(result.params.at("second"), "param%23");
}

TEST(MatcherTest, MatchesEncodedAndUnencodedNonAsciiLiterals)
{
  constexpr auto literal = "/caf\xC3\xA9";
  constexpr auto encoded = "/caf%C3%A9";

  EXPECT_TRUE(path_to_regex::match(literal)(encoded).matched);
  EXPECT_TRUE(path_to_regex::match(encoded)(literal).matched);
}

TEST(MatcherTest, DecodesNonAsciiParameterNames)
{
  const auto result = path_to_regex::match("/:caf\xC3\xA9")("/value");

  ASSERT_TRUE(result.matched);
  EXPECT_EQ(result.params.at("caf\xC3\xA9"), "value");
}

TEST(MatcherTest, TreatsWindowsSeparatorsAsSegmentBoundaries)
{
  const auto matcher = path_to_regex::match(R"(C:\files\:name)");
  const auto result = matcher("C:\\files\\report.txt\\");

  ASSERT_TRUE(result.matched);
  EXPECT_EQ(result.params.at("name"), "report.txt");
  EXPECT_FALSE(matcher(R"(C:\files)").matched);
  EXPECT_FALSE(matcher(R"(C:\files\subdir\report.txt)").matched);
}

TEST(MatcherTest, MatchesSpecialCharactersAsLiterals)
{
  constexpr auto path = "/;,:@&=+$-_.!~*()";
  EXPECT_TRUE(path_to_regex::match(path)(path).matched);
}

TEST(MatcherTest, KeepsNestedConstraintGroupsOutOfParameterIndexes)
{
  const auto matcher = path_to_regex::match("/:kind((foo|bar))-:id");

  const auto [matched, params] = matcher("/bar-7");

  ASSERT_TRUE(matched);
  EXPECT_EQ(params.at("kind"), "bar");
  EXPECT_EQ(params.at("id"), "7");
}

TEST(MatcherTest, PreservesRelativeAndWindowsCaptureIndices)
{
  for (const char separator : {'/', '\\'}) {
    const std::string prefix = separator == '/' ? "foo" : "C:";
    const auto matcher = path_to_regex::match(prefix + separator + ":kind((foo|bar))" + separator + ":id");
    const auto result = matcher(prefix + separator + "bar" + separator + "42");
    ASSERT_TRUE(result.matched);
    EXPECT_EQ(result.params.at("id"), "42");
  }
}

TEST(MatcherTest, LocatesParametersAfterManyInternalCaptureGroups)
{
  const std::string inner = std::string(20, '(') + 'x' + std::string(20, ')');
  const auto matcher = path_to_regex::match("relative/:pathParam(" + inner + ")/:id");
  const auto result = matcher("relative/x/42");
  ASSERT_TRUE(result.matched);
  EXPECT_EQ(result.params.at("pathParam"), "x");
  EXPECT_EQ(result.params.at("id"), "42");
}

TEST(MatcherTest, SupportsOptionalCompleteSegments)
{
  const auto matcher = path_to_regex::match("/users/:id?");

  const auto without_id = matcher("/users");
  const auto with_id = matcher("/users/7");

  ASSERT_TRUE(without_id.matched);
  EXPECT_EQ(without_id.params.at("id"), "");
  ASSERT_TRUE(with_id.matched);
  EXPECT_EQ(with_id.params.at("id"), "7");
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

TEST(MatcherTest, MatchesCompositeSegmentsWithoutDelimiterBacktracking)
{
  std::string pattern{"/"};
  for (std::size_t i = 0; i < path_to_regex::matcher::view_result::capacity; ++i)
    pattern += ":p" + std::to_string(i) + '-';
  pattern += 'Z';

  std::string adversarial_path{"/"};
  for (std::size_t i = 0; i < 256; ++i)
    adversarial_path += "x-";
  adversarial_path += 'Y';

  const auto matcher = path_to_regex::match(pattern);
  path_to_regex::matcher::view_result result;
  EXPECT_FALSE(matcher.match(adversarial_path, result));
}

TEST(MatcherTest, IgnoresNestedConstraintCapturesInCompositeSegments)
{
  const auto matcher = path_to_regex::match("/:kind((foo|bar))-:id([0-9]+)");
  const auto result = matcher("/bar-42");

  ASSERT_TRUE(result.matched);
  EXPECT_EQ(result.params.at("kind"), "bar");
  EXPECT_EQ(result.params.at("id"), "42");
}

TEST(MatcherTest, AppliesCaseSensitivityToCompositeSegments)
{
  const auto matcher = path_to_regex::match("/v:major-ALPHA:minor", path_to_regex::case_sensitivity::case_insensitive);
  const auto result = matcher("/V2-alpha3");

  ASSERT_TRUE(result.matched);
  EXPECT_EQ(result.params.at("major"), "2");
  EXPECT_EQ(result.params.at("minor"), "3");
}

} // namespace
