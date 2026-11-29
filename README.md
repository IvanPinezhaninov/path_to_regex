# Path-to-Regex for C++

[![C++](https://img.shields.io/badge/C%2B%2B-17-blue.svg)](https://en.cppreference.com/w/cpp/17)
[![License](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)
[![Build](https://img.shields.io/github/actions/workflow/status/IvanPinezhaninov/path_to_regex/build-and-test.yml?label=Build)](https://github.com/IvanPinezhaninov/path_to_regex/actions/workflows/build-and-test.yml)
[![Coverage](https://img.shields.io/codecov/c/github/IvanPinezhaninov/path_to_regex)](https://codecov.io/gh/IvanPinezhaninov/path_to_regex)

A C++17 library for matching paths and extracting named parameters. Compile a
pattern once and reuse the matcher for subsequent paths. Parameter constraints
are handled by RE2 to avoid catastrophic regex backtracking.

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

The example above prints `42`.

Supported pattern syntax:

- `:id` - named parameter
- `:id(\d+)` - parameter with an RE2 constraint
- `*path` - wildcard
- `{/:id}` - optional part of a pattern
- `:id?` - optional parameter

There is also a `uuid` constraint for hexadecimal UUIDs in the 8-4-4-4-12 format.

### URL paths

For HTTP routing, use the stricter `url_path` syntax. This example matches
a path prefix:

```cpp
path_to_regex::matcher_options options;
options.syntax = path_to_regex::pattern_syntax::url_path;
options.mode = path_to_regex::match_mode::prefix;

const auto route = path_to_regex::match("/api/:tenant", options);
```

By default, URL matching is case-sensitive and ignores a single trailing slash.
Required parameters cannot be empty. When a segment contains multiple pattern
parts, the matcher tries splits from left to right and uses the first one that
satisfies all parameter constraints.

If you need to match the same encoded URL path against several patterns, use
`url_path_view` to avoid splitting the path repeatedly. You can copy the
corresponding `matcher::parameters` while the path and matcher are still alive.

For hot paths, use `matcher::view_result` to reuse the result and get captures
as non-owning views. Reusing the result invalidates the previous views. Do not
keep these views after the matcher, result, or matched path is destroyed.

## Build

To build the library and run the tests:

```sh
cmake -S . -B build -DPATH_TO_REGEX_BUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

CMake downloads specific versions of RE2, Abseil and GoogleTest as needed.

Build options:

- `PATH_TO_REGEX_USE_BUNDLED_RE2=OFF` - use an installed RE2
- `BUILD_SHARED_LIBS=ON` - build a shared library
- `PATH_TO_REGEX_INSTALL=ON` - enable package installation

If the parent project already defines `re2::re2`, CMake uses that target
in preference to the bundled or system RE2.

### Linking

The CMake target is the same whether you install the library or add it to
your project directly:

```cmake
target_link_libraries(MyApplication PRIVATE path_to_regex::path_to_regex)
```

## License

[MIT](LICENSE)

## Author

[Ivan Pinezhaninov](mailto:ivan.pinezhaninov@gmail.com)
