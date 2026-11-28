# Path-to-Regex for C++

[![Language C++17](https://img.shields.io/badge/language-C%2B%2B17-004482?style=flat-square
)](https://en.cppreference.com/w/cpp/17) [![MIT License](https://img.shields.io/github/license/IvanPinezhaninov/path_to_regex?label=license&style=flat-square)](http://opensource.org/licenses/MIT) [![Build status](https://img.shields.io/github/actions/workflow/status/IvanPinezhaninov/path_to_regex/build-and-test.yml?style=flat-square
)](https://github.com/IvanPinezhaninov/path_to_regex/actions/workflows/build-and-test.yml) [![Codecov](https://img.shields.io/codecov/c/github/IvanPinezhaninov/path_to_regex?style=flat-square)](https://codecov.io/gh/IvanPinezhaninov/path_to_regex)

## Overview
A C++17 library inspired by [path-to-regexp](https://github.com/pillarjs/path-to-regexp), designed for compiling path patterns into fast reusable matchers and extracting dynamic segments from paths.

Route constraints are compiled with RE2, providing linear-time matching without
catastrophic regular-expression backtracking. By default CMake builds pinned
RE2 and Abseil versions. A parent project can provide an existing `re2::re2`
target, or select an installed RE2 with
`-DPATH_TO_REGEX_USE_BUNDLED_RE2=OFF`.
Constraints follow RE2 syntax; constructs that require backtracking, such as
backreferences and look-around assertions, are rejected when a matcher is
created.

## Build

The library is static by default. Use CMake's standard `BUILD_SHARED_LIBS`
option when a shared library is preferred:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build

# Shared library instead:
cmake -S . -B build-shared -DCMAKE_BUILD_TYPE=Release -DBUILD_SHARED_LIBS=ON
```

Consumers should link the `path_to_regex::path_to_regex` target. RE2 remains a
private implementation dependency.

## Usage

```cpp
#include <iostream>
#include <path_to_regex/path_to_regex.h>

int main()
{
  auto matcher = path_to_regex::match("/api/v1/download/:file{.:ext}");

  auto [matched, params] = matcher("/api/v1/download/archive.zip");
  if (matched)
    std::cout << "File '" << params["file"] << "' with extension '" << params["ext"] << "' requested" << std::endl;
  else
    std::cerr << "Wrong path" << std::endl;

  return EXIT_SUCCESS;
}
```

For routing hot paths, reuse `matcher::view_result`. This overload does not
allocate for ordinary ASCII paths and leaves captured values percent-encoded:

```cpp
auto matcher = path_to_regex::match("/users/:id");
path_to_regex::matcher::view_result result;

if (matcher.match("/users/42", result)) {
  auto id = result.find("id"); // std::optional<std::string_view>{"42"}
}
```

The matcher and input path must outlive the parameter views. Use `operator()`
when an owning map with decoded strings is more convenient.

### Parameters
Parameters capture arbitrary strings in a path by matching up to the end of a segment or the next token. They are defined by placing a colon before the parameter name (:foo), with names consisting of alphanumeric characters.
```cpp
auto matcher = path_to_regex::match("/:category/:id");

auto [matched, params] = matcher("/products/123");
//=> matched: true, params: {{"category", "products"}, {"id", "123"}}
```

### Optional
Braces can be used to specify optional sections within a path.
```cpp
auto matcher = path_to_regex::match("/download/:file{.:ext}");

auto [matched, params] = matcher("/download/archive");
//=> matched: true, params: {{ "file", "archive"}, {"ext", ""}}

auto [matched, params] = matcher("/download/archive.zip");
//=> matched: true, params: {{ "file", "archive"}, {"ext", "zip"}}
```

### Wildcard
Wildcard parameters can match multiple characters across several segments. They are similar to regular parameters but are defined by prefixing the parameter name with an asterisk (*foo).
```cpp
auto matcher = path_to_regex::match("/*foo");

matcher("/bar/baz");
//=> matched: true, params: {{ "foo", "bar/baz"}}
```

## Benchmarks

The benchmark covers literal, dynamic, numeric, and generic RE2-constrained routes,
including first hit, last hit, and miss cases over 10, 100, and 1000 routes.

```sh
cmake -S . -B build/benchmark -DCMAKE_BUILD_TYPE=Release -DPATH_TO_REGEX_BUILD_BENCHMARKS=ON
cmake --build build/benchmark --target path_to_regex_benchmark
./build/benchmark/benchmarks/path_to_regex_benchmark
```

## License
This code is distributed under the [MIT License](LICENSE)

## Author
[Ivan Pinezhaninov](mailto:ivan.pinezhaninov@gmail.com)
