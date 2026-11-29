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

#ifndef PATH_TO_REGEX_PATH_TO_REGEX_H
#define PATH_TO_REGEX_PATH_TO_REGEX_H

#include <array>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>

#include <path_to_regex/export.h>

namespace path_to_regex {

/** Controls whether ASCII path comparisons are case-sensitive. */
enum class case_sensitivity { case_sensitive, case_insensitive };

/** Controls whether the pattern must consume the complete path. */
enum class match_mode { exact, prefix };

/** Controls whether one terminal slash is significant. */
enum class trailing_slash_policy { strict, ignore };

/** Selects the permissive compatibility grammar or strict URL route grammar. */
enum class pattern_syntax { compatible, url_path };

/** Options used while compiling and matching a path pattern. */
struct matcher_options {
  constexpr matcher_options() noexcept = default;
  constexpr matcher_options(case_sensitivity value) noexcept
    : sensitivity{value}
  {}

  case_sensitivity sensitivity = case_sensitivity::case_sensitive;
  match_mode mode = match_mode::exact;
  trailing_slash_policy trailing_slash = trailing_slash_policy::ignore;
  pattern_syntax syntax = pattern_syntax::compatible;

  /** Maximum input size for a generic RE2 segment constraint; zero means unlimited. */
  std::size_t constraint_segment_limit = 0;
};

namespace details {
class compiled_pattern;
}

/** A compiled path pattern that can be reused across requests. */
class PATH_TO_REGEX_API matcher {
public:
  /** A non-owning parameter captured by the allocation-free matching API. */
  struct parameter_view {
    std::string_view name;
    std::string_view value;
  };

  /** Reusable non-owning result intended for routing hot paths. */
  class view_result {
  public:
    /** Maximum number of parameters accepted by one path pattern. */
    static constexpr std::size_t capacity = 16;

    using const_iterator = const parameter_view*;

    view_result() = default;
    view_result(const view_result&) = delete;
    view_result& operator=(const view_result&) = delete;
    view_result(view_result&&) = delete;
    view_result& operator=(view_result&&) = delete;

    [[nodiscard]] bool matched() const noexcept;
    [[nodiscard]] bool empty() const noexcept;
    [[nodiscard]] std::size_t size() const noexcept;
    [[nodiscard]] const_iterator begin() const noexcept;
    [[nodiscard]] const_iterator end() const noexcept;
    [[nodiscard]] std::optional<std::string_view> find(std::string_view name) const noexcept;

  private:
    friend class details::compiled_pattern;

    bool m_matched = false;
    std::size_t m_size = 0;
    std::array<parameter_view, capacity> m_values{};
    std::string m_encoded_path;
  };

  /** Owning result with percent-decoded parameter strings. */
  struct result {
    bool matched = false;
    std::unordered_map<std::string, std::string> params;
  };

  matcher(const matcher&) noexcept;
  matcher& operator=(const matcher&) noexcept;
  matcher(matcher&&) noexcept;
  matcher& operator=(matcher&&) noexcept;
  ~matcher();

  /** Matches a path and returns owning, decoded parameters. */
  [[nodiscard]] result operator()(std::string_view path) const;

  /**
   * Matches into a reusable result without allocations for common literal and simple parameter paths.
   * Views are invalidated when output is reused and can also refer to path or this matcher.
   */
  bool match(std::string_view path, view_result& output) const;

  /** Returns the stored source pattern, normalized when URL syntax is selected. */
  [[nodiscard]] std::string_view source() const noexcept;

  /** Returns an owning copy of source(). */
  [[nodiscard]] std::string pattern() const;

  /** Returns the number of leading required segments usable by a router index. */
  [[nodiscard]] std::size_t indexable_segment_count() const noexcept;

  /** Returns a literal index key, or no value when the segment is dynamic. */
  [[nodiscard]] std::optional<std::string_view> indexable_literal(std::size_t index) const noexcept;

private:
  explicit matcher(std::shared_ptr<const details::compiled_pattern> pattern) noexcept;

  std::shared_ptr<const details::compiled_pattern> m_pattern;

  friend PATH_TO_REGEX_API matcher match(std::string_view, matcher_options);
};

/** Compiles a path pattern into a reusable matcher. */
[[nodiscard]] PATH_TO_REGEX_API matcher match(std::string_view path,
                                              matcher_options options = {});

} // namespace path_to_regex

#endif // PATH_TO_REGEX_PATH_TO_REGEX_H
