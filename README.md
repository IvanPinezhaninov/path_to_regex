# Path-to-Regex for C++

[![C++](https://img.shields.io/badge/C%2B%2B-17-blue.svg)](https://en.cppreference.com/w/cpp/17)
[![License](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)
[![Build](https://img.shields.io/github/actions/workflow/status/IvanPinezhaninov/path_to_regex/build-and-test.yml?label=Build)](https://github.com/IvanPinezhaninov/path_to_regex/actions/workflows/build-and-test.yml)
[![Coverage](https://img.shields.io/codecov/c/github/IvanPinezhaninov/path_to_regex)](https://codecov.io/gh/IvanPinezhaninov/path_to_regex)

Path-to-Regex is a small C++17 library for compiling path patterns into fast,
reusable matchers and extracting named parameters. Constraints use RE2, so
matching does not suffer from catastrophic regular-expression backtracking.

## Usage

```cpp
#include <iostream>

#include <path_to_regex/path_to_regex.h>

int main()
{
  const auto matcher = path_to_regex::match("/users/:id");
  const auto result = matcher("/users/42");

  if (result.matched)
    std::cout << result.params.at("id") << '\n';
}
```

Patterns support named parameters (`:id`), RE2 constraints (`:id(\d+)`),
wildcards (`*path`), optional parts (`{/:id}`), and optional parameters
(`:id?`). The `uuid` constraint matches hexadecimal UUIDs in the standard
8-4-4-4-12 format.

HTTP routers should select the stricter URL syntax:

```cpp
path_to_regex::matcher_options options;
options.syntax = path_to_regex::pattern_syntax::url_path;
options.mode = path_to_regex::match_mode::prefix;

const auto route = path_to_regex::match("/api/:tenant", options);
```

URL matching is case-sensitive and ignores one trailing slash by default.
`matcher::view_result` provides reusable non-owning captures for hot paths;
its views are invalidated when the result is reused and must not outlive the
matcher, result, or matched path.

## Build

```sh
cmake -S . -B build -DPATH_TO_REGEX_BUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

CMake downloads pinned RE2, Abseil, and GoogleTest releases when needed. Set
`PATH_TO_REGEX_USE_BUNDLED_RE2=OFF` to use an installed RE2 and
`BUILD_SHARED_LIBS=ON` to build a shared library.

Whether installed or added to a parent build, link the same target:

```cmake
target_link_libraries(MyApplication PRIVATE path_to_regex::path_to_regex)
```

Installable package builds require `PATH_TO_REGEX_INSTALL=ON` and
`PATH_TO_REGEX_USE_BUNDLED_RE2=OFF`.

## License

Path-to-Regex is distributed under the [MIT License](LICENSE).

## Author

[Ivan Pinezhaninov](mailto:ivan.pinezhaninov@gmail.com)
