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

#include <atomic>
#include <cstdlib>
#include <gtest/gtest.h>
#include <new>
#include <path_to_regex/path_to_regex.h>

namespace {

std::atomic_size_t allocationCount{};
thread_local bool countAllocations{};

TEST(AllocationTest, MatchesCommonPreparedPathsWithoutAllocating)
{
  path_to_regex::matcher_options options;
  options.syntax = path_to_regex::pattern_syntax::url_path;
  const auto matcher = path_to_regex::match("/users/:id([0-9]+)/:name.:ext", options);
  const path_to_regex::url_path_view path{"/users/42/archive.tar.gz"};
  path_to_regex::matcher::parameters params;
  allocationCount = 0;
  countAllocations = true;
  const bool ok = matcher.match(path, params);
  countAllocations = false;
  ASSERT_TRUE(ok);
  EXPECT_EQ(allocationCount.load(), 0U);
  const auto saved = params;
  EXPECT_FALSE(matcher.match(path_to_regex::url_path_view{"/wrong"}, params));
  EXPECT_TRUE(params.empty());
  EXPECT_EQ(saved.at("name"), "archive");
}

} // namespace

#if defined(__GNUC__) || defined(__clang__)
#define PATH_TO_REGEX_NOINLINE __attribute__((noinline))
#else
#define PATH_TO_REGEX_NOINLINE
#endif

PATH_TO_REGEX_NOINLINE void* operator new(std::size_t size)
{
  if (countAllocations) allocationCount.fetch_add(1, std::memory_order_relaxed);
  if (void* value = std::malloc(size == 0 ? 1 : size)) return value;
  throw std::bad_alloc{};
}

PATH_TO_REGEX_NOINLINE void* operator new(std::size_t size, const std::nothrow_t&) noexcept
{
  try {
    return ::operator new(size);
  } catch (const std::bad_alloc&) {
    return nullptr;
  }
}

PATH_TO_REGEX_NOINLINE void operator delete(void* value, const std::nothrow_t&) noexcept
{
  std::free(value);
}

PATH_TO_REGEX_NOINLINE void operator delete(void* value) noexcept
{
  std::free(value);
}

PATH_TO_REGEX_NOINLINE void operator delete(void* value, std::size_t) noexcept
{
  std::free(value);
}

#undef PATH_TO_REGEX_NOINLINE
