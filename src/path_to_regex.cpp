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

#include <utility>

namespace path_to_regex {

bool matcher::view_result::matched() const noexcept
{
  return m_matched;
}

bool matcher::view_result::empty() const noexcept
{
  return m_size == 0;
}

std::size_t matcher::view_result::size() const noexcept
{
  return m_size;
}

matcher::view_result::const_iterator matcher::view_result::begin() const noexcept
{
  return m_values.data();
}

matcher::view_result::const_iterator matcher::view_result::end() const noexcept
{
  return m_values.data() + m_size;
}

std::optional<std::string_view> matcher::view_result::find(std::string_view name) const noexcept
{
  for (const auto& value : *this)
    if (value.name == name) return value.value;
  return std::nullopt;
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
