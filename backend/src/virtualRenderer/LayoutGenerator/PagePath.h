#pragma once

#include <string>

// Where a page lives, for the browser's address bar (ui::Page.url_path): "/" for
// home, "/debate/<id>" inside a debate, "/debate/<id>/claim/<id>" when the
// reader is focused on one claim's branch, empty where there is no address to
// give. A copied address opens the same view; see frontend/src/display/route.ts.
inline std::string PagePath(const std::string& pageId, int debateId, int focusClaimId = 0) {
    if (pageId == "debate" && debateId > 0) {
        return "/debate/" + std::to_string(debateId) +
               (focusClaimId > 0 ? "/claim/" + std::to_string(focusClaimId) : std::string());
    }
    if (pageId == "home") return "/";
    return "";
}
