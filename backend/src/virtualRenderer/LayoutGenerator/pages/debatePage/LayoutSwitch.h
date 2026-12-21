#pragma once
// The before/after switch (a temporary comparison aid), on the Brief and the
// Debate tab of a debate with the simple layout switched on (BriefLayout.h):
// two plain links, the old layout (?layout=full) and the new one, the one
// showing filled in. The address keeps the choice as the reader moves on.

#include "../../ComponentGenerator.h"

#include <string>
#include <utility>
#include <vector>

namespace layout_switch {

inline ui::Component Build(const std::string& idPrefix, bool simple) {
    ui::Component bar = ComponentGenerator::createContainer(idPrefix, "", "", "", "", "", "", "");
    for (const auto& [k, v] : std::vector<std::pair<std::string, std::string>>{
             {"display", "flex"}, {"flex-direction", "row"}, {"flex-wrap", "wrap"}, {"align-items", "center"},
             {"gap", "8px"}, {"padding", "8px 12px"}, {"border", "2px dashed var(--accent)"},
             {"border-radius", "var(--radius)"}, {"overflow", "visible"}}) {
        (*bar.mutable_css())[k] = v;
    }
    ui::Component label = ComponentGenerator::createText(idPrefix + "Label", "Compare layouts:", "", "", "", "");
    (*label.mutable_css())["color"] = "var(--text-2)";
    (*label.mutable_css())["font-size"] = "14px";
    (*label.mutable_css())["margin"] = "0";
    ComponentGenerator::addChild(&bar, label);
    auto choice = [&](const std::string& id, const std::string& words, bool current, const std::string& href) {
        ui::Component c = ComponentGenerator::createText(id, current ? words + " \xE2\x80\x94 showing" : words,
                                                         "", "", "", "");
        auto& css = *c.mutable_css();
        css["padding"] = "6px 12px";
        css["border-radius"] = "9999px";
        css["font-size"] = "14px";
        css["font-weight"] = "600";
        css["margin"] = "0";
        css["text-decoration"] = "none";
        css["border"] = "1px solid var(--accent)";
        css["white-space"] = "nowrap";
        if (current) {
            css["background"] = "var(--accent)";
            css["color"] = "var(--bg, #fff)";
        } else {
            css["color"] = "var(--accent)";
            ComponentGenerator::addAttribute(&c, "data-href", href);
        }
        ComponentGenerator::addChild(&bar, c);
    };
    choice(idPrefix + "Before", "Before (old layout)", !simple, "?layout=full");
    choice(idPrefix + "After", "After (new layout)", simple, "?");
    return bar;
}

}  // namespace layout_switch
