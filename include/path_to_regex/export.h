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

#ifndef PATH_TO_REGEX_EXPORT_H
#define PATH_TO_REGEX_EXPORT_H

#if defined(_WIN32) || defined(__CYGWIN__)
#if defined(PATH_TO_REGEX_LIBRARY_BUILD)
#define PATH_TO_REGEX_API __declspec(dllexport)
#elif defined(PATH_TO_REGEX_USE_SHARED)
#define PATH_TO_REGEX_API __declspec(dllimport)
#else
#define PATH_TO_REGEX_API
#endif
#elif defined(PATH_TO_REGEX_LIBRARY_BUILD)
#define PATH_TO_REGEX_API __attribute__((visibility("default")))
#else
#define PATH_TO_REGEX_API
#endif

#endif // PATH_TO_REGEX_EXPORT_H
