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

#include "detail/compiled_pattern.h"

#include <stdexcept>
#include <utility>

namespace path_to_regex {

url_path_view::url_path_view(std::string_view path) noexcept
  : m_source{path}
{
  if (path.empty() || path.front() != '/') return;
  path.remove_prefix(1);
  while (!path.empty()) {
    const auto slash = path.find('/');
    if (slash == 0) return;
    if (m_size == capacity) {
      m_too_many = true;
      return;
    }
    m_segments[m_size++] = path.substr(0, slash);
    if (slash == std::string_view::npos) break;
    path.remove_prefix(slash + 1);
  }
  m_valid = true;
}

matcher::parameters::parameters(parameter_view single) noexcept
  : m_matched{true}
  , m_size{1}
  , m_values{single}
{}

bool matcher::parameters::matched() const noexcept
{
  return m_matched;
}

bool matcher::parameters::empty() const noexcept
{
  return m_size == 0;
}

std::size_t matcher::parameters::size() const noexcept
{
  return m_size;
}

matcher::parameters::const_iterator matcher::parameters::begin() const noexcept
{
  return m_values.data();
}

matcher::parameters::const_iterator matcher::parameters::end() const noexcept
{
  return m_values.data() + m_size;
}

std::optional<std::string_view> matcher::parameters::find(std::string_view name) const noexcept
{
  for (const auto& value : *this)
    if (value.name == name) return value.value;
  return std::nullopt;
}

std::string_view matcher::parameters::at(std::string_view name) const
{
  if (const auto value = find(name)) return *value;
  throw std::out_of_range{"missing path parameter"};
}

matcher::matcher(std::shared_ptr<const details::compiled_pattern> pattern) noexcept
  : m_pattern{std::move(pattern)}
{}

matcher::matcher(const matcher&) noexcept = default;
matcher& matcher::operator=(const matcher&) noexcept = default;
matcher::matcher(matcher&&) noexcept = default;
matcher& matcher::operator=(matcher&&) noexcept = default;
matcher::~matcher() = default;

matcher::result matcher::operator()(std::string_view path) const
{
  view_result view;
  result output;
  output.matched = match(path, view);
  if (!output.matched) return output;
  if (!view.empty()) output.params.reserve(view.size());
  for (const auto& parameter : view)
    output.params.emplace(parameter.name, details::percent_decode(parameter.value));
  return output;
}

bool matcher::match(std::string_view path, view_result& output) const
{
  return details::match_pattern(*m_pattern, path, output);
}

bool matcher::match(const url_path_view& path, parameters& output) const
{
  return details::match_pattern(*m_pattern, path, output);
}

std::string_view matcher::source() const noexcept
{
  return details::pattern_source(*m_pattern);
}

std::string matcher::pattern() const
{
  return details::pattern_source(*m_pattern);
}

std::size_t matcher::indexable_segment_count() const noexcept
{
  return details::indexable_segment_count(*m_pattern);
}

std::optional<std::string_view> matcher::indexable_literal(std::size_t index) const noexcept
{
  return details::indexable_literal(*m_pattern, index);
}

matcher match(std::string_view path, matcher_options options)
{
  return matcher{details::compile_pattern(path, options)};
}

} // namespace path_to_regex
