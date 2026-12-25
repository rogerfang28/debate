#pragma once

#include <string>

// The site's spacing scale: every gap, margin and padding a page sets is one
// of these steps, never a literal number. The sizes live in one place,
// frontend/src/styles/index.css (--space-1 .. --space-6):
//
//   Step(1)  4px   inside a line: a dot and its word, a name and its tag
//   Step(2)  8px   between lines of one thing: a title and its details
//   Step(3) 12px   between things in a group: a label and its card, rows
//   Step(4) 16px   inside a card: its padding
//   Step(5) 24px   between groups inside a section
//   Step(6) 34px   between sections
namespace spacing {

inline std::string Step(int n) {
    return "var(--space-" + std::to_string(n) + ")";
}

// Two or four steps, for padding and margin shorthands: Pad(2, 4) is
// "var(--space-2) var(--space-4)". 0 means no space.
inline std::string Pad(int a, int b) {
    auto s = [](int n) { return n == 0 ? std::string("0") : Step(n); };
    return s(a) + " " + s(b);
}
inline std::string Pad(int top, int right, int bottom, int left) {
    auto s = [](int n) { return n == 0 ? std::string("0") : Step(n); };
    return s(top) + " " + s(right) + " " + s(bottom) + " " + s(left);
}

}  // namespace spacing
