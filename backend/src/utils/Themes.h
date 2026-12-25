#pragma once

#include <string>
#include <vector>

// The colour themes a reader can pick. A theme is only a set of colours: the
// names here, a [data-theme] block in frontend/src/styles/index.css, and the
// list in frontend/src/display/theme.ts. The first is the default.
namespace themes {

inline const std::vector<std::string>& Names() {
    static const std::vector<std::string> names{"dark", "light"};
    return names;
}

inline bool IsTheme(const std::string& name) {
    for (const auto& n : Names()) {
        if (n == name) return true;
    }
    return false;
}

}  // namespace themes
