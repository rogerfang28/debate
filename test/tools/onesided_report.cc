// onesided_report.cc -- print where a debate's record runs one way
//
// Reads a debate from a database and prints every part OneSided.h finds:
// one-sided parts (ranked, with the deciding reply), the parts still argued,
// and the lists the Brief and the map show. Read-only.
//
//   onesided_report <debate_id> [debates_db] [users_db]

#include <cctype>
#include <cstdlib>
#include <iostream>
#include <string>

#include "database/debate/UserDatabase.h"
#include "database/sqlite/Database.h"
#include "debateModerator/DebateModerator.h"
#include "debateModerator/buildResponse/debatePageResponse/BuildCollection.h"
#include "utils/Branch.h"
#include "utils/Log.h"
#include "utils/OneSided.h"
#include "utils/PartState.h"
#include "utils/BasisRegistry.h"
#include "virtualRenderer/LayoutGenerator/pages/debatePage/FullDebateView/FullDebatePageInfoParser.h"
#include "utils/pathUtils.h"

namespace {

int numberAfter(const std::string& payload, const std::string& key) {
    const std::string needle = "\"" + key + "\":";
    const size_t at = payload.find(needle);
    int value = 0;
    for (size_t i = at == std::string::npos ? payload.size() : at + needle.size();
         i < payload.size() && std::isdigit(static_cast<unsigned char>(payload[i])); ++i) {
        value = value * 10 + (payload[i] - '0');
    }
    return value;
}

const char* signalName(onesided::Signal s) {
    switch (s) {
        case onesided::Signal::Conceded: return "conceded";
        case onesided::Signal::Agreed: return "agreed across sides";
        case onesided::Signal::Checkable: return "checkable";
        default: return "none";
    }
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "Usage: onesided_report <debate_id> [debates_db] [users_db]" << std::endl;
        return 1;
    }
    const int debateId = std::atoi(argv[1]);
    if (argc >= 3) _putenv_s("DB_PATH", argv[2]);
    const std::string usersPath = argc >= 4 ? argv[3] : utils::getDatabasePath();
    Log::init(LogLevel::Warn);

    Database usersDb(usersPath);
    UserDatabase users(usersDb);
    DebateModerator moderator(usersDb);
    DebateWrapper& dw = moderator.getDebateWrapper();
    const debate::Collection c = BuildCollection::BuildForDebateAndUsers(debateId, dw.findUsersInDebate(debateId), dw);

    std::vector<onesided::Concession> concessions;
    for (const debate::Move& m : dw.getMovesForDebate(debateId)) {
        if (m.type() != debate::CONCEDE) continue;
        const int rel = numberAfter(m.payload(), "challenge_relation_id");
        if (rel > 0) concessions.push_back({rel, m.actor_id()});
    }
    auto nameOf = [&](int id) { return id > 0 ? users.getUsername(id) : std::string(); };
    auto sentence = [&](int id) {
        auto it = c.claims_by_id().find(id);
        std::string s = it == c.claims_by_id().end() ? std::string() : it->second.sentence();
        return s.size() > 140 ? s.substr(0, 137) + "..." : s;
    };
    auto kind = [&](int id) {
        auto it = c.claims_by_id().find(id);
        if (it == c.claims_by_id().end() || it->second.sources_size() == 0) return std::string();
        const std::string k = it->second.sources(0).kind();
        return k.empty() ? std::string("other") : k;
    };

    const auto parts = onesided::FindParts(c, concessions, nameOf);
    const branch::Tree tree = branch::TreeOf(c);
    const onesided::Lists lists = onesided::ListsOf(parts, tree);

    std::cout << "Debate " << debateId << ": " << c.claims_by_id_size() << " claims, " << parts.size() << " parts, "
              << concessions.size() << " concessions" << std::endl;
    auto print = [&](const onesided::Part& p) {
        std::cout << "  [" << p.claimId << "] " << (p.subdebate ? "subdebate " : "") << p.holder << ": " << sentence(p.claimId) << std::endl;
        std::cout << "      " << p.label() << (p.waitingLine().empty() ? "" : " | " + p.waitingLine())
                  << " | signal: " << signalName(p.signal) << (p.agreed && p.checkable ? " + checkable" : "")
                  << " | waiting: " << p.waitingAgainst << " against, " << p.waitingFor << " for" << std::endl;
        if (p.decidingId > 0) {
            std::cout << "      deciding [" << p.decidingId << "] " << p.replier << " (" << kind(p.decidingId) << "): "
                      << sentence(p.decidingId) << std::endl;
            if (p.lastId != p.decidingId) std::cout << "      last [" << p.lastId << "] " << p.lastBy << ": " << sentence(p.lastId) << std::endl;
        }
        if (p.agreedId > 0) std::cout << "      agreed: [" << p.agreedId << "] " << p.agreedBy << " (" << p.agreedCamp << ")" << std::endl;
        if (p.checkableId > 0) std::cout << "      checkable: [" << p.checkableId << "] " << p.checkableBy << " (" << p.checkableKind << ")" << std::endl;
        std::cout << "      reason: " << onesided::Reason(p) << std::endl;
    };
    std::cout << "\n== START HERE (" << lists.startHere.size() << ")" << std::endl;
    for (const auto* p : lists.startHere) print(*p);
    std::cout << "\n== WHERE THE REAL ARGUMENT IS (" << lists.argued.size() << ")" << std::endl;
    for (const auto* p : lists.argued) print(*p);
    std::cout << "\n== ALL PARTS" << std::endl;
    for (const auto& [id, p] : parts) {
        std::cout << "  [" << id << "] " << (p.state == onesided::State::OneSided ? "ONE-SIDED" : p.state == onesided::State::Contested ? "contested" : "last-word")
                  << " " << (p.againstTop ? "against" : "for") << " " << p.holder << " | " << p.label()
                  << " | deciding " << p.decidingId << " (" << p.replier << ")" << std::endl;
    }

    // Every subdebate, nested ones too, with the simple layout's state word
    // (PartState.h), whether it has a written conclusion, and how deep it sits.
    rendering_info::FullDebateViewInfo info = FullDebatePageInfoParser::ParseFullDebateViewInfo(c, 0, "", 0);
    for (const debate::Move& m : dw.getMovesForDebate(debateId)) {
        if (m.type() != debate::CONCEDE) continue;
        const int rel = numberAfter(m.payload(), "challenge_relation_id");
        if (rel <= 0) continue;
        info.add_conceded_relation_ids(rel);
        info.add_conceder_ids(m.actor_id());
        info.add_concession_claim_ids(numberAfter(m.payload(), "concession_claim_id"));
    }
    std::cout << "\n== SUBDEBATES" << std::endl;
    std::map<std::string, int> counts;
    int total = 0;
    for (const auto& [id, step] : tree.parentStep) {
        if (!bases::Groups(step.basis)) continue;
        int depth = 0;
        for (int at = id, guard = 0; tree.parentOf.count(at) && guard < 100; at = tree.parentOf.at(at), ++guard) {
            auto ps = tree.parentStep.find(at);
            if (ps != tree.parentStep.end() && bases::Groups(ps->second.basis)) ++depth;
        }
        std::string word = part_state::WordFor(id, parts, info);
        auto p = parts.find(id);
        if (p != parts.end() && p->second.conceded) word = "Conceded";
        ++counts[word];
        ++total;
        auto it = c.claims_by_id().find(id);
        const bool hasConclusion = it != c.claims_by_id().end() && !it->second.conclusion().empty();
        std::cout << "  [" << id << "] depth " << depth << (step.against ? " against" : " for") << " | " << word
                  << (hasConclusion ? " | has conclusion" : "") << " | " << sentence(id) << std::endl;
    }
    std::cout << "  total " << total;
    for (const auto& [word, n] : counts) std::cout << ", " << word << " " << n;
    std::cout << std::endl;
    return 0;
}
