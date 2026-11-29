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

#include <path_to_regex/path_to_regex.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <new>
#include <string>
#include <string_view>
#include <vector>

namespace {

std::atomic_size_t allocationCount{};
bool countAllocations{};
volatile std::size_t resultSink{};

struct RouteSet final {
  std::vector<path_to_regex::matcher> routes;
  std::string first;
  std::string last;
  std::string miss;
};

RouteSet makeRoutes(std::size_t count, std::string_view suffix)
{
  path_to_regex::matcher_options options;
  options.syntax = path_to_regex::pattern_syntax::url_path;
  RouteSet result;
  result.routes.reserve(count);
  for (std::size_t i = 0; i < count; ++i)
    result.routes.emplace_back(path_to_regex::match("/api/item" + std::to_string(i) + std::string{suffix}, options));

  const bool hasParameter = !suffix.empty();
  result.first = hasParameter ? "/api/item0/42" : "/api/item0";
  result.last =
      hasParameter ? "/api/item" + std::to_string(count - 1) + "/42" : "/api/item" + std::to_string(count - 1);
  result.miss = hasParameter ? "/api/missing/42" : "/api/missing";
  return result;
}

void runCase(const RouteSet& routes, std::string_view kind, std::string_view position, std::string_view target,
             std::size_t iterations = 0)
{
  if (iterations == 0) iterations = std::max<std::size_t>(1000, 200000 / routes.routes.size());
  path_to_regex::matcher::parameters match_result;
  const path_to_regex::url_path_view path{target};

  auto scan = [&] {
    bool matched = false;
    for (const auto& route : routes.routes) {
      if (!route.match(path, match_result)) continue;
      matched = true;
      break;
    }
    resultSink += matched ? 1U : 0U;
  };

  for (int i = 0; i < 32; ++i)
    scan();
  allocationCount.store(0, std::memory_order_relaxed);
  countAllocations = true;
  const auto started = std::chrono::steady_clock::now();
  for (std::size_t i = 0; i < iterations; ++i)
    scan();
  const auto elapsed = std::chrono::steady_clock::now() - started;
  countAllocations = false;

  const auto nanoseconds = std::chrono::duration<double, std::nano>{elapsed}.count() / static_cast<double>(iterations);
  const auto allocations =
      static_cast<double>(allocationCount.load(std::memory_order_relaxed)) / static_cast<double>(iterations);
  std::cout << kind << ',' << routes.routes.size() << ',' << position << ',' << iterations << ',' << std::fixed
            << std::setprecision(2) << nanoseconds << ',' << allocations << '\n';
}

void runCompositeCase()
{
  std::string pattern{"/"};
  for (std::size_t i = 0; i < path_to_regex::matcher::view_result::capacity; ++i)
    pattern += ":p" + std::to_string(i) + '-';
  pattern += 'Z';

  std::string path{"/"};
  for (std::size_t i = 0; i < 256; ++i)
    path += "x-";
  path += 'Y';

  RouteSet routes;
  path_to_regex::matcher_options options;
  options.syntax = path_to_regex::pattern_syntax::url_path;
  routes.routes.emplace_back(path_to_regex::match(pattern, options));
  runCase(routes, "composite", "adversarial-miss", path, 1000);
}

void runCompilationCase()
{
  constexpr std::size_t iterations = 1000;
  allocationCount.store(0, std::memory_order_relaxed);
  countAllocations = true;
  const auto started = std::chrono::steady_clock::now();
  for (std::size_t i = 0; i < iterations; ++i) {
    const auto matcher = path_to_regex::match("/api/items/:name([a-z]+)-:id([0-9]+)");
    resultSink += matcher.indexable_segment_count();
  }
  const auto elapsed = std::chrono::steady_clock::now() - started;
  countAllocations = false;

  const auto nanoseconds = std::chrono::duration<double, std::nano>{elapsed}.count() / static_cast<double>(iterations);
  const auto allocations =
      static_cast<double>(allocationCount.load(std::memory_order_relaxed)) / static_cast<double>(iterations);
  std::cout << "compile,1,composite," << iterations << ',' << std::fixed << std::setprecision(2) << nanoseconds << ','
            << allocations << '\n';
}

} // namespace

void* operator new(std::size_t size)
{
  if (countAllocations) allocationCount.fetch_add(1, std::memory_order_relaxed);
  if (void* value = std::malloc(size)) return value;
  throw std::bad_alloc{};
}

void operator delete(void* value) noexcept
{
  std::free(value);
}

void operator delete(void* value, std::size_t) noexcept
{
  std::free(value);
}

int main()
{
  std::cout << "kind,routes,position,iterations,ns_per_operation,allocations_per_operation\n";
  for (const auto count : {std::size_t{10}, std::size_t{100}, std::size_t{1000}}) {
    struct Variant {
      std::string_view kind;
      std::string_view suffix;
    };
    for (const auto value : {Variant{"exact", ""}, Variant{"dynamic", "/:id"}, Variant{"decimal", "/:id([0-9]+)"},
                             Variant{"bounded-decimal", "/:id([0-9]{1,8})"}, Variant{"re2", "/:id([0-9]+[a-z]?)"}}) {
      const auto routes = makeRoutes(count, value.suffix);
      runCase(routes, value.kind, "first", routes.first);
      runCase(routes, value.kind, "last", routes.last);
      runCase(routes, value.kind, "miss", routes.miss);
    }
  }
  runCompositeCase();
  runCompilationCase();
  return EXIT_SUCCESS;
}
