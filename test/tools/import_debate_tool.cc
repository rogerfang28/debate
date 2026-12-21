// import_debate_tool.cc -- replay a scenario file into a database
//
// The replay logic itself lives in backend/src/utils/ScenarioImporter, because
// AI debate generation replays scenarios too and two copies would drift.

#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

#include "database/sqlite/Database.h"
#include "debateModerator/DebateModerator.h"
#include "utils/Log.h"
#include "utils/ScenarioImporter.h"
#include "utils/pathUtils.h"

int main(int argc, char** argv) {
    // --into N: write the scenario's debate back under id N. Debate N is deleted
    // first (its claims, links, moves, members, summaries, chats and brief), then
    // the scenario creates its debate with id N, so a re-imported debate keeps its
    // address. For a scenario that creates one debate.
    int intoId = 0;
    std::vector<char*> args;
    for (int i = 0; i < argc; ++i) {
        if (std::string(argv[i]) == "--into" && i + 1 < argc) {
            intoId = std::atoi(argv[++i]);
            continue;
        }
        args.push_back(argv[i]);
    }
    argc = static_cast<int>(args.size());
    argv = args.data();
    if (argc < 2) {
        std::cerr << "Usage: import_debate_tool <scenario.pbtxt> [db_path] [users_db_path] [--into N]" << std::endl;
        std::cerr << std::endl;
        std::cerr << "  db_path        debates database. Defaults to DB_PATH, then the built-in path." << std::endl;
        std::cerr << "  users_db_path  users database. Defaults to db_path." << std::endl;
        std::cerr << std::endl;
        std::cerr << "  Production splits these (backend/debates.sqlite3 + backend/users.sqlite3)." << std::endl;
        std::cerr << "  Importing into a live database WITHOUT users_db_path creates the scenario's" << std::endl;
        std::cerr << "  users in the debates file, where the server never looks -- so claims end up" << std::endl;
        std::cerr << "  attributed to whoever happens to hold that id in the real users file." << std::endl;
        return 1;
    }

    const std::string scenario_path = argv[1];
    if (argc >= 3) {
        _putenv_s("DB_PATH", argv[2]);
    }
    const std::string users_db_path = (argc >= 4) ? argv[3] : utils::getDatabasePath();

    Log::init(LogLevel::Warn);

    bool loaded_ok = false;
    debate_test::TestScenario scenario = scenario::LoadFromFile(scenario_path, loaded_ok);
    if (!loaded_ok) {
        return 1;
    }
    if (scenario.steps_size() == 0) {
        std::cerr << "[import_debate_tool] Scenario '" << scenario.name() << "' has no steps." << std::endl;
        return 1;
    }

    std::cout << "[import_debate_tool] Importing scenario '" << scenario.name() << "' ("
               << scenario.steps_size() << " step(s))" << std::endl;
    std::cout << "                     debates: " << utils::getDatabasePath() << std::endl;
    std::cout << "                     users:   " << users_db_path << std::endl;

    if (intoId > 0) {
        Database debatesDb(utils::getDatabasePath());
        const std::string id = std::to_string(intoId);
        for (const char* table : {"STATEMENTS", "LINKS", "MOVES", "DEBATE_MEMBERS", "SUMMARIES", "CHATS", "BRIEFS"}) {
            debatesDb.execute(std::string("DELETE FROM ") + table + " WHERE DEBATE_ID = " + id + ";");
        }
        debatesDb.execute("DELETE FROM DEBATE WHERE ID = " + id + ";");
        _putenv_s("DEBATE_IMPORT_INTO_ID", id.c_str());
        std::cout << "                     into:    debate " << id << " (replaced)" << std::endl;
    }

    Database usersDb(users_db_path);
    DebateModerator moderator(usersDb);
    scenario::Importer importer(moderator);
    const bool success = importer.Run(scenario);

    return success ? 0 : 1;
}
