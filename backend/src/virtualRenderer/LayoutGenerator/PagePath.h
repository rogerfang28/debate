#pragma once

#include <string>

// Where a page lives, for the browser's address bar (ui::Page.url_path): "/" for
// home (LayoutGenerator gives its About tab "/about"), "/debate/<id>" inside a debate, "/debate/<id>/claim/<id>" when the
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

// A person's profile: "/user/@<handle>" for a member whose username can sit
// in an address as it is (letters, digits, _ - .), else "/person/<id>" (a
// quoted person, the AI's account, an old name with other characters).
inline std::string ProfilePath(int userId, const std::string& username, const std::string& kind) {
    bool plain = (kind == "member" || kind == "closed") && !username.empty();
    for (const char c : username) {
        const bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' ||
                        c == '-' || c == '.';
        if (!ok) plain = false;
    }
    return plain ? "/user/@" + username : "/person/" + std::to_string(userId);
}
