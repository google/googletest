// Copyright 2013, Google Inc.
// All rights reserved.
//
// Redistribution and use in source and binary forms, with or without
// modification, are permitted provided that the following conditions are
// met:
//
//     * Redistributions of source code must retain the above copyright
// notice, this list of conditions and the following disclaimer.
//     * Redistributions in binary form must reproduce the above
// copyright notice, this list of conditions and the following disclaimer
// in the documentation and/or other materials provided with the
// distribution.
//     * Neither the name of Google Inc. nor the names of its
// contributors may be used to endorse or promote products derived from
// this software without specific prior written permission.
//
// THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
// "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
// LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
// A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
// OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
// SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
// LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
// DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
// THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
// (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
// OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

// Google Mock - a framework for writing C++ mock classes.
//
// This file implements some matchers that depend on gmock-matchers.h.
//
// Note that tests are implemented in gmock-matchers_test.cc rather than
// gmock-more-matchers-test.cc.

// IWYU pragma: private, include "gmock/gmock.h"
// IWYU pragma: friend gmock/.*

#ifndef GOOGLEMOCK_INCLUDE_GMOCK_GMOCK_MORE_MATCHERS_H_
#define GOOGLEMOCK_INCLUDE_GMOCK_GMOCK_MORE_MATCHERS_H_

#include <iterator>
#include <ostream>
#include <string>
#include <string_view>
#include <type_traits>

#include "gmock/gmock-matchers.h"

namespace testing {

// Silence C4100 (unreferenced formal
// parameter) for MSVC
GTEST_DISABLE_MSC_WARNINGS_PUSH_(4100)

namespace internal {

// Implements the polymorphic IsEmpty matcher, which
// can be used as a Matcher<T> as long as T is a container that defines empty()
// or size(), a range, or a C-style string.
class [[nodiscard]] IsEmptyMatcher {
 public:
  template <typename MatcheeContainerType>
  bool MatchAndExplain(const MatcheeContainerType& c,
                       MatchResultListener* listener) const {
    using P = const MatcheeContainerType*;

    constexpr bool kHasEmpty =
        !std::is_void_v<decltype(Empty(std::declval<P>()))>;
    constexpr bool kHasSize =
        !std::is_void_v<decltype(Size(std::declval<P>()))>;
    constexpr bool kHasBegin =
        !std::is_void_v<decltype(Begin(std::declval<P>()))>;

    if constexpr (kHasEmpty) {
      if (std::empty(c)) {
        return true;
      }

      if (listener->IsInterested()) {
        if constexpr (kHasSize) {
          PrintSize(std::size(c), listener);
        } else if constexpr (kHasBegin) {
          PrintDistance(std::begin(c), std::end(c), listener);
        } else {
          PrintUnknownSize(listener);
        }
      }
    } else if constexpr (kHasSize) {
      const auto size = std::size(c);
      if (size == 0) {
        return true;
      }
      if (listener->IsInterested()) {
        PrintSize(size, listener);
      }
    } else {
      const auto begin = std::begin(c);
      const auto end = std::end(c);
      if (begin == end) {
        return true;
      }
      if (listener->IsInterested()) {
        PrintDistance(begin, end, listener);
      }
    }
    return false;
  }

  // Matches C-style strings.
  bool MatchAndExplain(const char* s, MatchResultListener* listener) const {
    if (s == nullptr) {
      return false;
    }
    return MatchAndExplain(std::string_view(s), listener);
  }
  bool MatchAndExplain(char* s, MatchResultListener* listener) const {
    return MatchAndExplain(static_cast<const char*>(s), listener);
  }

#if GTEST_HAS_STD_WSTRING
  // Matches C-style wide strings.
  bool MatchAndExplain(const wchar_t* s, MatchResultListener* listener) const {
    if (s == nullptr) {
      return false;
    }
    return MatchAndExplain(std::wstring_view(s), listener);
  }
  bool MatchAndExplain(wchar_t* s, MatchResultListener* listener) const {
    return MatchAndExplain(static_cast<const wchar_t*>(s), listener);
  }
#endif  // GTEST_HAS_STD_WSTRING

  // Describes what this matcher matches.
  void DescribeTo(std::ostream* os) const { *os << "is empty"; }

  void DescribeNegationTo(std::ostream* os) const { *os << "isn't empty"; }

 private:
  template <typename SizeType>
  static void PrintSize(const SizeType& size, MatchResultListener* listener) {
    *listener << "whose size is " << size;
  }

  static void PrintUnknownSize(MatchResultListener* listener) {
    *listener << "whose size is unknown";
  }

  // Counting the elements of a single-pass range would consume it.
  template <typename It>
  static void PrintDistance(const It& begin,
                            /* non-deduced type */
                            const std::enable_if_t<true, It>& end,
                            MatchResultListener* listener) {
    if constexpr (std::is_base_of_v<
                      std::forward_iterator_tag,
                      typename std::iterator_traits<It>::iterator_category>) {
      PrintSize(std::distance(begin, end), listener);
    } else {
      PrintUnknownSize(listener);
    }
  }

  // Doesn't actually need to be implemented.
  template <class C>
  static decltype(std::begin(std::declval<const C&>())) Begin(const C*);
  static void Begin(const void*);

  // Doesn't actually need to be implemented.
  template <class C>
  static decltype(std::empty(std::declval<const C&>())) Empty(const C*);
  static void Empty(const void*);

  // Doesn't actually need to be implemented.
  template <class C>
  static decltype(std::size(std::declval<const C&>())) Size(const C*);
  static void Size(const void*);
};

}  // namespace internal

// Creates a polymorphic matcher that checks if the given object is empty. See
// the matcher documentation for details on what types are supported.
inline PolymorphicMatcher<internal::IsEmptyMatcher> IsEmpty() {
  return MakePolymorphicMatcher(internal::IsEmptyMatcher());
}

// Define a matcher that matches a value that evaluates in boolean
// context to true.  Useful for types that define "explicit operator
// bool" operators and so can't be compared for equality with true
// and false.
MATCHER(IsTrue, negation ? "is false" : "is true") {
  return static_cast<bool>(arg);
}

// Define a matcher that matches a value that evaluates in boolean
// context to false.  Useful for types that define "explicit operator
// bool" operators and so can't be compared for equality with true
// and false.
MATCHER(IsFalse, negation ? "is true" : "is false") {
  return !static_cast<bool>(arg);
}

GTEST_DISABLE_MSC_WARNINGS_POP_()  // 4100

}  // namespace testing

#endif  // GOOGLEMOCK_INCLUDE_GMOCK_GMOCK_MORE_MATCHERS_H_
