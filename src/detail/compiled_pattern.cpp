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

#include "compiled_pattern.h"

#include <algorithm>
#include <cctype>
#include <stdexcept>
#include <unordered_set>
#include <utility>

#include <re2/re2.h>

namespace path_to_regex::details {

class regular_expression {
public:
  regular_expression(std::string expression, case_sensitivity sensitivity, bool never_capture,
                     bool byte_pattern = false)
    : m_value{std::move(expression), options(sensitivity, never_capture, byte_pattern)}
  {
    if (!m_value.ok()) throw std::invalid_argument{"invalid regular expression: " + m_value.error()};
  }

  [[nodiscard]] bool match(std::string_view value) const
  {
    return re2::RE2::FullMatch(re2::StringPiece{value.data(), value.size()}, m_value);
  }

  [[nodiscard]] bool match(std::string_view value, re2::StringPiece* captures, int capture_count) const
  {
    const auto input = re2::StringPiece{value.data(), value.size()};
    return m_value.Match(input, 0, value.size(), re2::RE2::ANCHOR_BOTH, captures, capture_count);
  }

  int named_group(const std::string& name) const
  {
    return m_value.NamedCapturingGroups().at(name);
  }

private:
  static re2::RE2::Options options(case_sensitivity sensitivity, bool never_capture, bool byte_pattern)
  {
    re2::RE2::Options result;
    result.set_log_errors(false);
    if (byte_pattern) {
      result.set_encoding(re2::RE2::Options::EncodingLatin1);
      result.set_dot_nl(true);
    }
    result.set_case_sensitive(sensitivity == case_sensitivity::case_sensitive);
    result.set_never_capture(never_capture);
    return result;
  }

  re2::RE2 m_value;
};

inline std::string percent_encode(std::string_view str)
{
  constexpr auto hex_chars = "0123456789ABCDEF";
  constexpr std::string_view special_chars = R"(!"#$%&'()*+,-./:;<=>?@[\]^_{|}~`)";

  std::string encoded;
  encoded.reserve(str.size() * 3);

  for (const char raw : str) {
    const auto ch = static_cast<unsigned char>(raw);
    const bool alphanumeric = (ch >= '0' && ch <= '9') || (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z');
    if (alphanumeric || special_chars.find(static_cast<char>(ch)) != std::string_view::npos) {
      encoded.push_back(static_cast<char>(ch));
    } else {
      encoded.push_back('%');
      encoded.push_back(hex_chars[ch >> 4]);
      encoded.push_back(hex_chars[ch & 0x0F]);
    }
  }

  return encoded;
}

std::string percent_decode(std::string_view str)
{
  std::string decoded;
  decoded.reserve(str.size());

  for (size_t i = 0; i < str.size();) {
    const auto first = i + 1 < str.size() ? static_cast<unsigned char>(str[i + 1]) : static_cast<unsigned char>(0);
    const auto second = i + 2 < str.size() ? static_cast<unsigned char>(str[i + 2]) : static_cast<unsigned char>(0);
    const auto is_hexadecimal = [](const unsigned char ch) {
      return (ch >= '0' && ch <= '9') || (ch >= 'A' && ch <= 'F') || (ch >= 'a' && ch <= 'f');
    };
    if (str[i] == '%' && i + 2 < str.size() && is_hexadecimal(first) && is_hexadecimal(second)) {
      unsigned char ch = 0;
      for (std::size_t j = 1; j < 3; ++j) {
        ch <<= 4;
        const auto hex = static_cast<unsigned char>(str[i + j]);
        ch |= static_cast<unsigned char>(
            (hex >= '0' && hex <= '9') ? (hex - '0') : ((hex & static_cast<unsigned char>(~0x20)) - 'A' + 10));
      }
      decoded.push_back(static_cast<char>(ch));
      i += 3;
    } else {
      decoded.push_back(str[i]);
      ++i;
    }
  }

  return decoded;
}

inline char find_separator(std::string_view path)
{
  return (path.find('/') <= path.find('\\')) ? '/' : '\\';
}

inline bool valid_parameter_name_character(unsigned char ch)
{
  return (ch >= '0' && ch <= '9') || (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || ch == '_' || ch == '%';
}

inline std::size_t constraint_end(std::string_view value, std::size_t open);
inline std::size_t optional_group_end(std::string_view pattern, std::size_t open);

inline std::string make_pattern(const std::string& path, std::vector<std::string>& keys, char separator,
                                const std::string& group_prefix)
{
  std::string pattern;
  const auto open_parameter = [&] { pattern += "(?P<" + group_prefix + std::to_string(keys.size()) + '>'; };

  for (std::size_t position = 0; position < path.size();) {
    const char ch = path[position];
    if (ch == '{') {
      const auto close = optional_group_end(path, position);
      if (close != std::string_view::npos) {
        auto subpattern = make_pattern(path.substr(position + 1, close - position - 1), keys, separator, group_prefix);
        if (!subpattern.empty()) pattern += "(?:" + subpattern + ")?";
        position = close + 1;
        continue;
      }
    }

    if (ch == ':' && position + 1 < path.size() &&
        valid_parameter_name_character(static_cast<unsigned char>(path[position + 1]))) {
      const auto name_start = ++position;
      while (position < path.size() && valid_parameter_name_character(static_cast<unsigned char>(path[position])))
        ++position;
      keys.push_back(percent_decode(std::string_view{path}.substr(name_start, position - name_start)));
      open_parameter();

      if (position < path.size() && path[position] == '(') {
        const auto close = constraint_end(path, position);
        if (close != std::string_view::npos && close != position + 1) {
          pattern.append(path, position + 1, close - position);
          position = close + 1;
          continue;
        }
      }
      pattern += "[^\\";
      pattern += separator;
      pattern += "]+?)";
      continue;
    }

    if (ch == '*' && position + 1 < path.size() &&
        valid_parameter_name_character(static_cast<unsigned char>(path[position + 1]))) {
      const auto name_start = ++position;
      while (position < path.size() && valid_parameter_name_character(static_cast<unsigned char>(path[position])))
        ++position;
      keys.push_back(percent_decode(std::string_view{path}.substr(name_start, position - name_start)));
      open_parameter();
      pattern += "\\S+?)";
      continue;
    }

    constexpr std::string_view regex_characters = R"(.^$*+?()|[]{}\)";
    if (regex_characters.find(ch) != std::string_view::npos) pattern.push_back('\\');
    pattern.push_back(ch);
    ++position;
  }

  return pattern;
}

inline std::string make_pattern(std::string_view path, std::vector<std::string>& keys, const std::string& group_prefix)
{
  auto encoded_path = percent_encode(path);
  auto separator = find_separator(path);
  auto pattern = make_pattern(encoded_path, keys, separator, group_prefix);
  if (pattern.empty() || pattern.back() != separator) {
    pattern += '\\';
    pattern += separator;
  }
  return '^' + pattern + "?$";
}

inline bool needs_percent_encoding(std::string_view str)
{
  constexpr std::string_view special_chars = R"(!"#$%&'()*+,-./:;<=>?@[\]^_{|}~`)";
  return std::any_of(str.begin(), str.end(), [special_chars](const char raw) {
    const auto ch = static_cast<unsigned char>(raw);
    const bool alphanumeric = (ch >= '0' && ch <= '9') || (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z');
    return !alphanumeric && special_chars.find(static_cast<char>(ch)) == std::string_view::npos;
  });
}

inline bool equal_character(char lhs, char rhs, case_sensitivity sensitivity)
{
  if (lhs == rhs) return true;
  if (sensitivity == case_sensitivity::case_sensitive) return false;
  const auto fold = [](const char raw) {
    const auto ch = static_cast<unsigned char>(raw);
    return static_cast<unsigned char>(ch >= 'A' && ch <= 'Z' ? ch + ('a' - 'A') : ch);
  };
  return fold(lhs) == fold(rhs);
}

inline bool equal_string(std::string_view lhs, std::string_view rhs, case_sensitivity sensitivity)
{
  return lhs.size() == rhs.size() &&
         std::equal(lhs.begin(), lhs.end(), rhs.begin(), [sensitivity](const char lhs_ch, const char rhs_ch) {
           return equal_character(lhs_ch, rhs_ch, sensitivity);
         });
}

inline std::size_t find_string(std::string_view value, std::string_view needle, std::size_t position,
                               case_sensitivity sensitivity)
{
  if (sensitivity == case_sensitivity::case_sensitive) return value.find(needle, position);
  if (needle.empty()) return position <= value.size() ? position : std::string_view::npos;
  while (position + needle.size() <= value.size()) {
    if (equal_string(value.substr(position, needle.size()), needle, sensitivity)) return position;
    ++position;
  }
  return std::string_view::npos;
}

inline std::size_t constraint_end(std::string_view value, std::size_t open)
{
  std::size_t depth = 1;
  bool escaped = false;
  bool character_class = false;
  for (std::size_t i = open + 1; i < value.size(); ++i) {
    const char ch = value[i];
    if (escaped) {
      escaped = false;
      continue;
    }
    if (ch == '\\') {
      escaped = true;
      continue;
    }
    if (ch == '[') {
      character_class = true;
      continue;
    }
    if (ch == ']' && character_class) {
      character_class = false;
      continue;
    }
    if (character_class) continue;
    if (ch == '(') {
      ++depth;
    } else if (ch == ')' && --depth == 0) {
      return i;
    }
  }
  return std::string_view::npos;
}

inline std::size_t optional_group_end(std::string_view pattern, std::size_t open)
{
  for (std::size_t i = open + 1; i < pattern.size(); ++i) {
    if (pattern[i] == '}') return i;
    if (pattern[i] == '{') return std::string_view::npos;
    if (pattern[i] == '(') {
      i = constraint_end(pattern, i);
      if (i == std::string_view::npos) return i;
    }
  }
  return std::string_view::npos;
}

// A slash inside a parameter constraint belongs to the expression.
inline std::size_t segment_end(std::string_view text)
{
  for (std::size_t i = 0; i < text.size(); ++i) {
    if (text[i] == '/') return i;
    if (text[i] != ':') continue;
    auto end = i + 1;
    while (end < text.size() && valid_parameter_name_character(static_cast<unsigned char>(text[end])))
      ++end;
    if (end == i + 1 || end == text.size() || text[end] != '(') continue;
    i = constraint_end(text, end);
    if (i == std::string_view::npos) return i;
  }
  return std::string_view::npos;
}

inline std::optional<std::string> expand_optional_segments(std::string_view pattern, bool strict)
{
  constexpr char optional_marker = '\x1f';
  std::string result;
  result.reserve(pattern.size());

  for (std::size_t i = 0; i < pattern.size(); ++i) {
    const char ch = pattern[i];
    if (ch == '(') {
      const auto end = constraint_end(pattern, i);
      if (end == std::string_view::npos) {
        result.append(pattern.substr(i));
        break;
      }
      result.append(pattern.substr(i, end - i + 1));
      i = end;
      continue;
    }
    if (ch != '{') {
      if (strict && ch == '}') throw std::invalid_argument{"unmatched path optional-group terminator"};
      result.push_back(ch);
      continue;
    }

    const auto close = optional_group_end(pattern, i);
    if (close == std::string_view::npos) {
      if (strict) throw std::invalid_argument{"unterminated or nested path optional group"};
      return std::nullopt;
    }
    const auto group = pattern.substr(i + 1, close - i - 1);
    if (group.size() < 2 || group.front() != '/' || segment_end(group.substr(1)) != std::string_view::npos) {
      if (strict) throw std::invalid_argument{"path optional group must contain one complete segment"};
      return std::nullopt;
    }
    if (strict &&
        (group[1] != ':' || (close + 1 < pattern.size() && pattern[close + 1] != '/' && pattern[close + 1] != '{')))
      throw std::invalid_argument{"optional group must contain a complete parameter segment"};
    result.append(group);
    result.push_back(strict ? '?' : optional_marker);
    i = close;
  }
  return result;
}

enum class fast_constraint_kind { none, decimal, bounded_decimal, hexadecimal, uuid, enumeration, regular_expression };

struct fast_constraint {
  fast_constraint_kind kind = fast_constraint_kind::none;
  std::size_t minimum_size = 0;
  std::size_t maximum_size = 0;
  std::vector<std::string> alternatives;
  std::unique_ptr<const regular_expression> expression;
};

struct fast_component {
  enum class kind { literal, parameter } type = kind::literal;
  std::string value;
  std::size_t key_index = 0;
  fast_constraint constraint;
};

struct fast_segment {
  bool optional = false;
  bool wildcard = false;
  std::size_t wildcard_key_index = 0;
  std::vector<fast_component> components;
  bool memoize_splits = false;
  std::unique_ptr<const regular_expression> literal_delimiters;
  std::vector<std::size_t> capture_keys;
};

struct fast_pattern {
  static constexpr std::size_t maximum_segments = url_path_view::capacity;
  static constexpr std::size_t maximum_parameters = matcher::view_result::capacity;

  case_sensitivity sensitivity = case_sensitivity::case_sensitive;
  match_mode mode = match_mode::exact;
  trailing_slash_policy trailing_slash = trailing_slash_policy::ignore;
  std::size_t constraint_segment_limit = 0;
  std::size_t indexable_segments = 0;
  std::vector<fast_segment> segments;
  std::string literal_path;
  std::string literal_prefix;
  bool literal_only = false;
  bool pattern_has_trailing_slash = false;

  [[nodiscard]] std::optional<std::string_view> indexable_literal(std::size_t index) const noexcept
  {
    if (index >= indexable_segments) return std::nullopt;
    const auto& components = segments[index].components;
    if (components.size() != 1 || components.front().type != fast_component::kind::literal) return std::nullopt;
    return components.front().value;
  }

  bool matches_constraint(const fast_constraint& constraint, std::string_view value) const
  {
    const auto all_decimal = [](std::string_view candidate) {
      return !candidate.empty() &&
             std::all_of(candidate.begin(), candidate.end(), [](const char ch) { return ch >= '0' && ch <= '9'; });
    };
    const auto all_hexadecimal = [](std::string_view candidate) {
      return !candidate.empty() && std::all_of(candidate.begin(), candidate.end(), [](const char ch) {
        return (ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f') || (ch >= 'A' && ch <= 'F');
      });
    };

    switch (constraint.kind) {
    case fast_constraint_kind::none:
      return true;
    case fast_constraint_kind::decimal:
      return all_decimal(value);
    case fast_constraint_kind::bounded_decimal:
      return (constraint_segment_limit == 0 || value.size() <= constraint_segment_limit) &&
             value.size() >= constraint.minimum_size && value.size() <= constraint.maximum_size && all_decimal(value);
    case fast_constraint_kind::hexadecimal:
      return all_hexadecimal(value);
    case fast_constraint_kind::uuid:
      if (value.size() != 36 || value[8] != '-' || value[13] != '-' || value[18] != '-' || value[23] != '-')
        return false;
      for (std::size_t i = 0; i < value.size(); ++i) {
        if (i == 8 || i == 13 || i == 18 || i == 23) continue;
        if (!all_hexadecimal(value.substr(i, 1))) return false;
      }
      return true;
    case fast_constraint_kind::enumeration:
      return std::any_of(
          constraint.alternatives.begin(), constraint.alternatives.end(),
          [this, value](const auto& alternative) { return equal_string(value, alternative, sensitivity); });
    case fast_constraint_kind::regular_expression:
      return (constraint_segment_limit == 0 || value.size() <= constraint_segment_limit) &&
             constraint.expression->match(value);
    }
    return false;
  }

  bool match_components(const fast_segment& pattern, std::size_t component_index, std::string_view value,
                        std::size_t value_index, std::array<std::string_view, maximum_parameters>& captures,
                        std::vector<std::unordered_set<std::size_t>>& visited) const
  {
    // Feasibility of the remaining suffix depends only on these two indices.
    if (!visited.empty() && !visited[component_index].insert(value_index).second) return false;
    if (component_index == pattern.components.size()) return value_index == value.size();
    const auto& component = pattern.components[component_index];
    if (component.type == fast_component::kind::literal) {
      if (value_index + component.value.size() > value.size() ||
          !equal_string(value.substr(value_index, component.value.size()), component.value, sensitivity))
        return false;
      return match_components(pattern, component_index + 1, value, value_index + component.value.size(), captures,
                              visited);
    }

    const auto saved = captures[component.key_index];
    if (component_index + 1 == pattern.components.size()) {
      const auto captured = value.substr(value_index);
      if (captured.empty() || !matches_constraint(component.constraint, captured)) return false;
      captures[component.key_index] = captured;
      return true;
    }

    const auto& delimiter = pattern.components[component_index + 1].value;
    if (component_index + 2 == pattern.components.size()) {
      if (value.size() - value_index <= delimiter.size()) return false;
      const auto end = value.size() - delimiter.size();
      const auto captured = value.substr(value_index, end - value_index);
      if (!equal_string(value.substr(end), delimiter, sensitivity) ||
          !matches_constraint(component.constraint, captured))
        return false;
      captures[component.key_index] = captured;
      return true;
    }
    auto delimiter_position = find_string(value, delimiter, value_index + 1, sensitivity);
    while (delimiter_position != std::string_view::npos) {
      const auto captured = value.substr(value_index, delimiter_position - value_index);
      if (matches_constraint(component.constraint, captured)) {
        captures[component.key_index] = captured;
        if (match_components(pattern, component_index + 1, value, delimiter_position, captures, visited)) return true;
      }
      captures[component.key_index] = saved;
      delimiter_position = find_string(value, delimiter, delimiter_position + 1, sensitivity);
    }
    return false;
  }

  bool match_segment(const fast_segment& pattern, std::string_view value,
                     std::array<std::string_view, maximum_parameters>& captures) const
  {
    const auto& last = pattern.components.back();
    if (pattern.memoize_splits && last.type == fast_component::kind::literal &&
        (value.size() < last.value.size() ||
         !equal_string(value.substr(value.size() - last.value.size()), last.value, sensitivity)))
      return false;
    if (pattern.literal_delimiters) {
      std::array<re2::StringPiece, maximum_parameters + 1> groups{};
      if (!pattern.literal_delimiters->match(value, groups.data(), static_cast<int>(pattern.capture_keys.size() + 1)))
        return false;
      for (std::size_t i = 0; i < pattern.capture_keys.size(); ++i)
        captures[pattern.capture_keys[i]] = {groups[i + 1].data(), groups[i + 1].size()};
      return true;
    }
    std::vector<std::unordered_set<std::size_t>> visited;
    if (pattern.memoize_splits) visited.resize(pattern.components.size() + 1);
    return match_components(pattern, 0, value, 0, captures, visited);
  }

  static void clear_captures(const fast_segment& segment, std::array<std::string_view, maximum_parameters>& captures)
  {
    for (const auto& component : segment.components)
      if (component.type == fast_component::kind::parameter) captures[component.key_index] = {};
  }

  bool match_from(const std::string_view* input, std::size_t input_size, std::size_t pattern_index,
                  std::size_t input_index, bool ending_matches,
                  std::array<std::string_view, maximum_parameters>& captures) const
  {
    if (pattern_index == segments.size())
      return input_index == input_size ? ending_matches : mode == match_mode::prefix;
    const auto& segment = segments[pattern_index];
    if (segment.wildcard) {
      if (input_index == input_size || !ending_matches) return false;
      const auto* first = input[input_index].data();
      const auto& last_segment = input[input_size - 1];
      const auto* last = last_segment.data() + last_segment.size();
      captures[segment.wildcard_key_index] = std::string_view{first, static_cast<std::size_t>(last - first)};
      return true;
    }

    if (input_index < input_size && match_segment(segment, input[input_index], captures) &&
        match_from(input, input_size, pattern_index + 1, input_index + 1, ending_matches, captures))
      return true;
    clear_captures(segment, captures);
    if (segment.optional && match_from(input, input_size, pattern_index + 1, input_index, ending_matches, captures))
      return true;
    clear_captures(segment, captures);
    return false;
  }

  bool consume_trailing_slash(std::string_view& path) const
  {
    const bool has_slash = path.size() > 1 && path.back() == '/';
    if (has_slash) path.remove_suffix(1);
    return trailing_slash == trailing_slash_policy::ignore || has_slash == pattern_has_trailing_slash;
  }

  // A definitive literal match or rejection avoids walking the parsed segments.
  std::optional<bool> check_literals(std::string_view path, bool ending_matches) const
  {
    if (path.empty()) return segments.empty();
    if (path.front() != '/' || (mode == match_mode::exact && !ending_matches)) return false;
    if (literal_only) {
      if (path.size() == literal_path.size()) return ending_matches && equal_string(path, literal_path, sensitivity);
      return mode == match_mode::prefix && path.size() > literal_path.size() &&
             (literal_path == "/" || (path[literal_path.size()] == '/' &&
                                      equal_string(path.substr(0, literal_path.size()), literal_path, sensitivity)));
    }
    if (!literal_prefix.empty() && (path.size() < literal_prefix.size() ||
                                    !equal_string(path.substr(0, literal_prefix.size()), literal_prefix, sensitivity)))
      return false;
    return std::nullopt;
  }

  bool match(std::string_view path, std::array<std::string_view, maximum_parameters>& captures) const
  {
    const bool ending_matches = consume_trailing_slash(path);
    if (auto result = check_literals(path, ending_matches)) return *result;
    if (path == "/") return segments.empty();

    std::array<std::string_view, maximum_segments> input;
    std::size_t input_size = 0;
    std::string_view remaining = path.substr(1);
    while (!remaining.empty()) {
      if (input_size == input.size()) return false;
      const auto slash = remaining.find('/');
      const auto segment = remaining.substr(0, slash);
      input[input_size++] = segment;
      remaining = slash == std::string_view::npos ? std::string_view{} : remaining.substr(slash + 1);
    }
    return match_from(input.data(), input_size, 0, 0, ending_matches, captures);
  }
};

inline bool parse_enumeration(std::string_view expression, std::vector<std::string>& alternatives)
{
  if (expression.find('|') == std::string_view::npos) return false;
  while (!expression.empty()) {
    const auto separator = expression.find('|');
    const auto item = expression.substr(0, separator);
    if (item.empty() || std::any_of(item.begin(), item.end(), [](const char ch) {
          return !valid_parameter_name_character(static_cast<unsigned char>(ch));
        })) {
      alternatives.clear();
      return false;
    }
    alternatives.emplace_back(item);
    expression = separator == std::string_view::npos ? std::string_view{} : expression.substr(separator + 1);
  }
  return alternatives.size() > 1;
}

inline bool parse_bounded_decimal(std::string_view expression, std::size_t& minimum, std::size_t& maximum)
{
  std::string_view bounds;
  if (expression.size() > 4 && expression.substr(0, 3) == "\\d{" && expression.back() == '}') {
    bounds = expression.substr(3, expression.size() - 4);
  } else if (expression.size() > 7 && expression.substr(0, 6) == "[0-9]{" && expression.back() == '}') {
    bounds = expression.substr(6, expression.size() - 7);
  } else {
    return false;
  }

  const auto parse_number = [](std::string_view value, std::size_t& result) {
    if (value.empty() || (value.size() > 1 && value.front() == '0')) return false;
    result = 0;
    for (const char ch : value) {
      if (ch < '0' || ch > '9') return false;
      const auto digit = static_cast<std::size_t>(ch - '0');
      result = result * 10 + digit;
      // RE2 accepts bounded repetitions up to 1000.
      if (result > 1000) return false;
    }
    return true;
  };

  const auto comma = bounds.find(',');
  if (comma == std::string_view::npos) {
    if (!parse_number(bounds, minimum)) return false;
    maximum = minimum;
  } else {
    if (!parse_number(bounds.substr(0, comma), minimum) || !parse_number(bounds.substr(comma + 1), maximum))
      return false;
  }
  return minimum <= maximum;
}

inline bool valid_url_parameter_name_character(unsigned char ch)
{
  return (ch >= '0' && ch <= '9') || (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || ch == '_';
}

inline std::optional<fast_pattern> compile_fast_pattern(std::string_view source, const matcher_options& options,
                                                        std::vector<std::string>& keys)
{
  const bool strict = options.syntax == pattern_syntax::url_path;
  if (strict && source.size() > 1 && source.substr(source.size() - 2) == "//")
    throw std::invalid_argument{"empty path segment"};
  if (!source.empty() && source.front() != '/') return std::nullopt;
  auto encoded = strict ? std::string{source} : percent_encode(source);
  const auto expanded = expand_optional_segments(encoded, strict);
  if (!expanded) return std::nullopt;

  fast_pattern result;
  result.sensitivity = options.sensitivity;
  result.mode = options.mode;
  result.trailing_slash = options.trailing_slash;
  result.constraint_segment_limit = options.constraint_segment_limit;
  result.pattern_has_trailing_slash = source.size() > 1 && source.back() == '/';
  std::unordered_set<std::string> parameter_names;
  std::string_view remaining{*expanded};
  if (!remaining.empty()) remaining.remove_prefix(1);
  if (!remaining.empty() && remaining.back() == '/') remaining.remove_suffix(1);
  if (remaining.empty()) {
    result.literal_only = true;
    result.literal_path = "/";
    return result;
  }

  while (!remaining.empty()) {
    if (result.segments.size() == fast_pattern::maximum_segments) {
      if (strict) throw std::invalid_argument{"too many path segments"};
      return std::nullopt;
    }
    const auto slash = segment_end(remaining);
    auto raw_segment = remaining.substr(0, slash);
    remaining = slash == std::string_view::npos ? std::string_view{} : remaining.substr(slash + 1);
    if (strict && raw_segment.empty()) throw std::invalid_argument{"path pattern contains an empty segment"};

    fast_segment segment;
    if (!strict && !raw_segment.empty() && raw_segment.back() == '\x1f') {
      segment.optional = true;
      raw_segment.remove_suffix(1);
    } else if (raw_segment.size() > 1 && raw_segment.back() == '?' && raw_segment.front() == ':') {
      segment.optional = true;
      raw_segment.remove_suffix(1);
    }

    const auto valid_name_character = [strict](const char ch) {
      const auto value = static_cast<unsigned char>(ch);
      return strict ? valid_url_parameter_name_character(value) : valid_parameter_name_character(value);
    };

    if (!raw_segment.empty() && raw_segment.front() == '*') {
      const bool valid_wildcard =
          raw_segment.size() > 1 && std::all_of(raw_segment.begin() + 1, raw_segment.end(), valid_name_character);
      if (!valid_wildcard) {
        if (strict) throw std::invalid_argument{"invalid path wildcard name"};
      } else if (!remaining.empty()) {
        if (strict) throw std::invalid_argument{"path wildcard must be the final segment"};
        return std::nullopt;
      } else {
        segment.wildcard = true;
        const auto name = strict ? std::string{raw_segment.substr(1)} : percent_decode(raw_segment.substr(1));
        if (!parameter_names.emplace(name).second) throw std::invalid_argument{"duplicate path parameter name"};
        if (keys.size() == fast_pattern::maximum_parameters) throw std::invalid_argument{"too many path parameters"};
        segment.wildcard_key_index = keys.size();
        keys.push_back(name);
        result.segments.push_back(std::move(segment));
        continue;
      }
    }

    std::size_t position = 0;
    while (position < raw_segment.size()) {
      if (raw_segment[position] != ':' || position + 1 == raw_segment.size() ||
          !valid_name_character(raw_segment[position + 1])) {
        if (strict && raw_segment[position] == ':') throw std::invalid_argument{"invalid path parameter name"};
        if (strict && (raw_segment[position] == '*' || raw_segment[position] == '?' || raw_segment[position] == '{' ||
                       raw_segment[position] == '}'))
          throw std::invalid_argument{"reserved character in path literal"};
        const auto start = position++;
        while (position < raw_segment.size() && (raw_segment[position] != ':' || position + 1 == raw_segment.size() ||
                                                 !valid_name_character(raw_segment[position + 1]))) {
          if (strict && raw_segment[position] == ':') throw std::invalid_argument{"invalid path parameter name"};
          if (strict && (raw_segment[position] == '*' || raw_segment[position] == '?' || raw_segment[position] == '{' ||
                         raw_segment[position] == '}'))
            throw std::invalid_argument{"reserved character in path literal"};
          ++position;
        }
        fast_component literal;
        literal.value = std::string{raw_segment.substr(start, position - start)};
        segment.components.push_back(std::move(literal));
        continue;
      }

      ++position;
      const auto name_start = position;
      while (position < raw_segment.size() && valid_name_character(raw_segment[position]))
        ++position;
      const auto name = strict ? std::string{raw_segment.substr(name_start, position - name_start)}
                               : percent_decode(raw_segment.substr(name_start, position - name_start));
      if (!segment.components.empty() && segment.components.back().type == fast_component::kind::parameter)
        throw std::invalid_argument{"adjacent path parameters are ambiguous"};
      if (!parameter_names.emplace(name).second) throw std::invalid_argument{"duplicate path parameter name"};
      if (keys.size() == fast_pattern::maximum_parameters) throw std::invalid_argument{"too many path parameters"};

      fast_component parameter;
      parameter.type = fast_component::kind::parameter;
      parameter.value = name;
      parameter.key_index = keys.size();
      keys.push_back(name);

      if (position < raw_segment.size() && raw_segment[position] == '(') {
        const auto close = constraint_end(raw_segment, position);
        if (close == std::string_view::npos) throw std::invalid_argument{"unterminated path parameter constraint"};
        const auto expression = raw_segment.substr(position + 1, close - position - 1);
        if (expression.empty()) throw std::invalid_argument{"empty path parameter constraint"};
        if (expression == "[0-9]+" || expression == "\\d+") {
          parameter.constraint.kind = fast_constraint_kind::decimal;
        } else if (parse_bounded_decimal(expression, parameter.constraint.minimum_size,
                                         parameter.constraint.maximum_size)) {
          parameter.constraint.kind = fast_constraint_kind::bounded_decimal;
        } else if (expression == "[0-9a-fA-F]+" || expression == "[0-9A-Fa-f]+") {
          parameter.constraint.kind = fast_constraint_kind::hexadecimal;
        } else if (expression == "uuid") {
          parameter.constraint.kind = fast_constraint_kind::uuid;
        } else if (parse_enumeration(expression, parameter.constraint.alternatives)) {
          parameter.constraint.kind = fast_constraint_kind::enumeration;
        } else {
          parameter.constraint.alternatives.clear();
          parameter.constraint.kind = fast_constraint_kind::regular_expression;
          parameter.constraint.expression =
              std::make_unique<regular_expression>(std::string{expression}, options.sensitivity, true);
        }
        position = close + 1;
      }
      segment.components.push_back(std::move(parameter));
    }
    if (segment.optional &&
        (segment.components.size() != 1 || segment.components.front().type != fast_component::kind::parameter)) {
      if (strict) throw std::invalid_argument{"only a complete path parameter segment may be optional"};
      return std::nullopt;
    }
    segment.memoize_splits =
        std::count_if(segment.components.begin(), segment.components.end(),
                      [](const auto& component) { return component.type == fast_component::kind::parameter; }) > 2;
    if (segment.memoize_splits && options.sensitivity == case_sensitivity::case_sensitive &&
        std::all_of(segment.components.begin(), segment.components.end(),
                    [](const auto& c) { return c.constraint.kind == fast_constraint_kind::none; })) {
      std::string expression;
      for (const auto& component : segment.components) {
        if (component.type == fast_component::kind::literal) expression += re2::RE2::QuoteMeta(component.value);
        else {
          expression += "(.+?)";
          segment.capture_keys.push_back(component.key_index);
        }
      }
      segment.literal_delimiters =
          std::make_unique<regular_expression>(std::move(expression), options.sensitivity, false, true);
    }
    result.segments.push_back(std::move(segment));
  }

  for (const auto& segment : result.segments) {
    if (!segment.optional && !segment.wildcard) {
      ++result.indexable_segments;
    } else {
      break;
    }
  }

  std::size_t literal_segment_count = 0;
  for (const auto& segment : result.segments) {
    if (segment.optional || segment.wildcard || segment.components.size() != 1 ||
        segment.components.front().type != fast_component::kind::literal)
      break;
    result.literal_prefix.push_back('/');
    result.literal_prefix += segment.components.front().value;
    ++literal_segment_count;
  }
  result.literal_only = literal_segment_count == result.segments.size();
  if (result.literal_only) {
    result.literal_path = result.literal_prefix;
    result.literal_prefix.clear();
  } else if (literal_segment_count != 0 && !result.segments[literal_segment_count].optional) {
    result.literal_prefix.push_back('/');
  }
  return result;
}

} // namespace path_to_regex::details

namespace path_to_regex::details {

class compiled_pattern final {
public:
  compiled_pattern(std::string source, matcher_options options)
    : m_options{options}
  {
    if (m_options.syntax == pattern_syntax::url_path) {
      if (source.empty()) source = "/";
      if (source.front() != '/') source.insert(source.begin(), '/');
    }
    m_source = std::move(source);
    m_fast_pattern = compile_fast_pattern(m_source, m_options, m_keys);
    if (m_fast_pattern) return;

    if (m_options.syntax == pattern_syntax::url_path || m_options.mode != match_mode::exact ||
        m_options.trailing_slash != trailing_slash_policy::ignore || m_options.constraint_segment_limit != 0)
      throw std::invalid_argument{"routing options require a URL path pattern"};

    // Relative and Windows-style patterns use the compatibility RE2 engine.
    m_keys.clear();
    std::string group_prefix = "pathParam";
    while (m_source.find(group_prefix) != std::string::npos)
      group_prefix += '_';
    auto expression = make_pattern(m_source, m_keys, group_prefix);
    if (m_keys.size() > matcher::view_result::capacity) throw std::invalid_argument{"too many path parameters"};
    m_regex = std::make_unique<regular_expression>(std::move(expression), m_options.sensitivity, false);
    for (std::size_t i = 0; i < m_keys.size(); ++i)
      m_group_indices.push_back(static_cast<std::size_t>(m_regex->named_group(group_prefix + std::to_string(i + 1))));
  }

  bool match(const url_path_view& path, matcher::parameters& output) const
  {
    if (m_options.syntax != pattern_syntax::url_path) throw std::invalid_argument{"prepared paths require URL syntax"};
    output.m_size = 0;
    output.m_matched = false;
    if (!path.valid()) return false;
    auto source = path.source();
    const auto& pattern = *m_fast_pattern;
    const bool ending_matches = pattern.consume_trailing_slash(source);
    if (auto result = pattern.check_literals(source, ending_matches)) {
      output.m_matched = *result;
      return *result;
    }
    std::array<std::string_view, fast_pattern::maximum_parameters> captures{};
    output.m_matched = pattern.match_from(path.data(), path.size(), 0, 0, ending_matches, captures);
    if (output.m_matched) {
      for (std::size_t i = 0; i < m_keys.size(); ++i)
        if (!captures[i].empty()) output.m_values[output.m_size++] = {m_keys[i], captures[i]};
    }
    return output.m_matched;
  }

  [[nodiscard]] bool match(std::string_view path, matcher::view_result& output) const
  {
    output.m_matched = false;
    output.m_size = 0;

    if (m_options.syntax == pattern_syntax::url_path) return match(url_path_view{path}, output);
    std::string_view encoded_path = path;
    if (needs_percent_encoding(path)) {
      output.m_encoded_path = percent_encode(path);
      encoded_path = output.m_encoded_path;
    } else {
      output.m_encoded_path.clear();
    }

    if (m_fast_pattern) {
      std::array<std::string_view, fast_pattern::maximum_parameters> captures{};
      output.m_matched = m_fast_pattern->match(encoded_path, captures);
      if (!output.m_matched) return false;
      output.m_size = 0;
      for (std::size_t i = 0; i < m_keys.size(); ++i) {
        output.m_values[output.m_size++] = {m_keys[i], captures[i]};
      }
      return true;
    }

    std::array<re2::StringPiece, fast_pattern::maximum_parameters + 1> local{};
    const auto count = m_group_indices.empty() ? 1 : m_group_indices.back() + 1;
    std::vector<re2::StringPiece> extra;
    if (count > local.size()) extra.resize(count);
    auto* captures = extra.empty() ? local.data() : extra.data();
    output.m_matched = m_regex->match(encoded_path, captures, static_cast<int>(count));
    if (!output.m_matched) return false;
    output.m_size = m_keys.size();
    for (std::size_t i = 0; i < m_keys.size(); ++i) {
      const auto& captured = captures[m_group_indices[i]];
      output.m_values[i] = {m_keys[i], captured.data() == nullptr ? std::string_view{}
                                                                  : std::string_view{captured.data(), captured.size()}};
    }
    return true;
  }

  [[nodiscard]] const std::string& source() const noexcept
  {
    return m_source;
  }

  [[nodiscard]] std::size_t indexable_segment_count() const noexcept
  {
    return m_fast_pattern ? m_fast_pattern->indexable_segments : 0;
  }

  [[nodiscard]] std::optional<std::string_view> indexable_literal(std::size_t index) const noexcept
  {
    return m_fast_pattern ? m_fast_pattern->indexable_literal(index) : std::nullopt;
  }

private:
  matcher_options m_options;
  std::string m_source;
  std::vector<std::string> m_keys;
  std::vector<std::size_t> m_group_indices;
  std::optional<fast_pattern> m_fast_pattern;
  std::unique_ptr<const regular_expression> m_regex;
};

} // namespace path_to_regex::details

namespace path_to_regex::details {

std::shared_ptr<const compiled_pattern> compile_pattern(std::string_view source, matcher_options options)
{
  return std::make_shared<compiled_pattern>(std::string{source}, options);
}

bool match_pattern(const compiled_pattern& pattern, std::string_view path, matcher::view_result& output)
{
  return pattern.match(path, output);
}

bool match_pattern(const compiled_pattern& pattern, const url_path_view& path, matcher::parameters& output)
{
  return pattern.match(path, output);
}

const std::string& pattern_source(const compiled_pattern& pattern) noexcept
{
  return pattern.source();
}

std::size_t indexable_segment_count(const compiled_pattern& pattern) noexcept
{
  return pattern.indexable_segment_count();
}

std::optional<std::string_view> indexable_literal(const compiled_pattern& pattern, std::size_t index) noexcept
{
  return pattern.indexable_literal(index);
}

} // namespace path_to_regex::details
