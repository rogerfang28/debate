# Test CMakeLists.txt for Debate Tool — tests branch
# Build: cd test && cmake -S . -B build -G Ninja && cmake --build build -j
# Test:  cd build && ctest --output-on-failure -j4
#
# Targets:
#   debate_tests       — unit tests (12 tests: DebateEventTest + PropagationTest)
#   debate_simulation  — .pbtxt scenario runner + JSON page generation
#
# Run separately:
#   ./build/debate_tests.exe           — all unit tests
#   ./build/debate_simulation.exe      — scenario tests only
#   ctest -R UnitTests                 — unit tests via ctest
#   ctest -R Scenario                 — scenario tests via ctest

cmake_minimum_required(VERSION 3.20)
project(DebateTests LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# --- vcpkg paths (repo root is parent of test/) ---
set(REPO_ROOT "${CMAKE_SOURCE_DIR}/..")
set(VCPKG_ROOT "${REPO_ROOT}/third_party/vcpkg" CACHE PATH "vcpkg root")
set(VCPKG_INSTALLED "${VCPKG_ROOT}/installed/x64-mingw-static")

# --- Compiler flags ---
add_compile_options(-Wno-deprecated -Wno-unused-variable -Wno-sign-compare)
add_definitions(-D_WIN32_WINNT=0x0A00 -DWIN32_LEAN_AND_MEAN -DNOMINMAX)
# Matches the backend. Without it httplib is built with no TLS, so any https
# URL throws from the client constructor -- and every real article link is
# https, which made the fetcher untestable here.
add_definitions(-DCPPHTTPLIB_OPENSSL_SUPPORT)

# --- Git commit hash (used by StepView/FullDebatePageGenerator for page title) ---
execute_process(
    COMMAND git log -1 --format=%h
    WORKING_DIRECTORY ${REPO_ROOT}
    OUTPUT_VARIABLE GIT_COMMIT_HASH
    OUTPUT_STRIP_TRAILING_WHITESPACE
)
add_definitions(-DGIT_COMMIT_HASH=\"${GIT_COMMIT_HASH}\")
# Static linking to avoid DLL dependencies
add_link_options(-static-libgcc -static-libstdc++)

# --- Include directories ---
include_directories(
    ${REPO_ROOT}/src/gen/cpp
    ${REPO_ROOT}/backend/src
    ${REPO_ROOT}/backend/src/database/sqlite
    ${REPO_ROOT}/backend/src/database/debate
    ${REPO_ROOT}/backend/src/utils
    ${VCPKG_INSTALLED}/include
)

# --- Generated protobuf sources ---
file(GLOB PB_SRC "${REPO_ROOT}/src/gen/cpp/*.pb.cc")

# --- Abseil libraries (glob all, link with --start-group for circular deps) ---
file(GLOB ABSL_LIBS "${VCPKG_INSTALLED}/lib/libabsl_*.a")

# --- Database layer source files (the code under test) ---
set(DB_SOURCES
    ${REPO_ROOT}/backend/src/database/sqlite/Database.cc
    ${REPO_ROOT}/backend/src/database/sqlite/databaseCommunicator.cc
    ${REPO_ROOT}/backend/src/database/debate/UserDatabase.cc
    ${REPO_ROOT}/backend/src/database/debate/DebateDatabase.cc
    ${REPO_ROOT}/backend/src/database/debate/StatementDatabase.cc
    ${REPO_ROOT}/backend/src/database/debate/DebateMembersDatabase.cc
    ${REPO_ROOT}/backend/src/database/debate/LinkDatabase.cc
    ${REPO_ROOT}/backend/src/database/debate/MoveDatabase.cc
    ${REPO_ROOT}/backend/src/database/debate/ChatDatabase.cc
    ${REPO_ROOT}/backend/src/database/debate/BriefDatabase.cc
    ${REPO_ROOT}/backend/src/database/debate/ActivityDatabase.cc
    ${REPO_ROOT}/backend/src/moveLog/MoveLogger.cc
    ${REPO_ROOT}/backend/src/moveLog/MoveBackfill.cc
    ${REPO_ROOT}/backend/src/utils/RelationBuilder.cc
    ${REPO_ROOT}/backend/src/statusEngine/StatusEngine.cc
    ${REPO_ROOT}/backend/src/database/debate/DatabaseWrapper.cc
    ${REPO_ROOT}/backend/src/utils/DebateWrapper.cc
    ${REPO_ROOT}/backend/src/utils/Log.cc
    ${REPO_ROOT}/backend/src/utils/pathUtils.cpp
)

# --- Event handler source files (the code under test) ---
set(HANDLER_SOURCES
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/DebateHandler/DebateHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/MoveUserHandler/MoveUserHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/AddClaimHandler/AddClaimHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/ChallengeHandler/ChallengeHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/EndorseHandler/EndorseHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/DeleteClaimHandler/DeleteClaimHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/EditClaimHandler/EditClaimHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/ConnectClaimsHandler/ConnectClaimsHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/ModifyClaimHandler/ModifyClaimHandler.cc
    # Dispatched from DebateModerator, so every target that links the moderator
    # needs it -- and it drags in the chat and the shared model client.
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/ChatHandler/ChatHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/BriefHandler/BriefHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/AiAuthorHandler/AiAuthorHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/TutorialHandler/TutorialHandler.cc
    ${REPO_ROOT}/backend/src/utils/TutorialLibrary.cc
    ${REPO_ROOT}/backend/src/utils/BasisRegistry.cc
    ${REPO_ROOT}/backend/src/utils/ExtractedDebateBuilder.cc
    ${REPO_ROOT}/backend/src/utils/ConnectionsDebateBuilder.cc
    ${REPO_ROOT}/backend/src/utils/DebateChat.cc
    ${REPO_ROOT}/backend/src/utils/DebateBrief.cc
    ${REPO_ROOT}/backend/src/utils/DebateGenerator.cc
    ${REPO_ROOT}/backend/src/utils/GeneratedDebateBuilder.cc
    ${REPO_ROOT}/backend/src/utils/ScenarioImporter.cc
    ${REPO_ROOT}/backend/src/utils/UrlFetcher.cc
    ${REPO_ROOT}/backend/src/utils/AiJobs.cc
    ${REPO_ROOT}/backend/src/utils/DebateTextFormatter.cc
    ${REPO_ROOT}/backend/src/utils/LlmClient.cc
)

# --- Moderator + response generators (needed by scenario runner) ---
set(MODERATOR_SOURCES
    ${REPO_ROOT}/backend/src/debateModerator/DebateModerator.cc
    # 1v1 matches: dispatched from the moderator, like the handlers.
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/DuelHandler/DuelHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/buildResponse/homePageResponse/HomePageResponseGenerator.cc
    ${REPO_ROOT}/backend/src/debateModerator/buildResponse/debatePageResponse/DebatePageResponseGenerator.cc
    # Accounts (names, renames, closing, the migration and the visitor sweep)
    # hang off the moderator; the username rules are used by it and the pages.
    ${REPO_ROOT}/backend/src/debateModerator/accounts/AccountService.cc
    # The admins' activity log: what is recorded, and the Activity view's numbers.
    ${REPO_ROOT}/backend/src/debateModerator/activity/ActivityLog.cc
    ${REPO_ROOT}/backend/src/utils/UsernamePolicy.cc
    # An admin's "Import debate": the handler and the text reader it uses.
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/ImportHandler/ImportHandler.cc
    ${REPO_ROOT}/backend/src/utils/DebateImport.cc
)

# --- Virtual renderer source files (step view / pbtxt generation) ---
set(RENDERER_SOURCES
    ${REPO_ROOT}/backend/src/virtualRenderer/LayoutGenerator/ComponentGenerator.cc
    ${REPO_ROOT}/backend/src/virtualRenderer/LayoutGenerator/pages/debatePage/StepView/StepView.cc
    ${REPO_ROOT}/backend/src/virtualRenderer/LayoutGenerator/pages/debatePage/BriefView/BriefView.cc
    ${REPO_ROOT}/backend/src/virtualRenderer/LayoutGenerator/pages/debatePage/DuelView/DuelView.cc
    ${REPO_ROOT}/backend/src/virtualRenderer/LayoutGenerator/pages/debatePage/FullDebateView/FullDebatePageInfoParser.cc
    ${REPO_ROOT}/backend/src/virtualRenderer/LayoutGenerator/pages/debatePage/FullDebateView/FullDebatePageGenerator.cc
    # The whole page as the site draws it (a match is drawn on top of the
    # ordinary debate page there).
    ${REPO_ROOT}/backend/src/virtualRenderer/LayoutGenerator/LayoutGenerator.cc
    ${REPO_ROOT}/backend/src/virtualRenderer/LayoutGenerator/pages/homePage/HomePageGenerator.cc
    ${REPO_ROOT}/backend/src/virtualRenderer/LayoutGenerator/pages/homePage/HomePageInfoParser.cc
    ${REPO_ROOT}/backend/src/virtualRenderer/LayoutGenerator/pages/debatePage/SingleStatementView/SingleDebatePageGenerator.cc
    ${REPO_ROOT}/backend/src/virtualRenderer/LayoutGenerator/pages/debatePage/SingleStatementView/SingleDebatePageInfoParser.cc
    ${REPO_ROOT}/backend/src/virtualRenderer/LayoutGenerator/pages/loginPage/LoginPageGenerator.cc
    ${REPO_ROOT}/backend/src/virtualRenderer/LayoutGenerator/pages/errorPage/ErrorPageGenerator.cc
    ${REPO_ROOT}/backend/src/database/virtualrenderer/VRUserDatabase.cc
    ${REPO_ROOT}/backend/src/debateModerator/buildResponse/debatePageResponse/BuildCollection.cc
    ${REPO_ROOT}/backend/src/virtualRenderer/utils/UserNameResolver.cc
    # Click -> event: a shared /debate/<id> link is parsed like a click.
    ${REPO_ROOT}/backend/src/virtualRenderer/ClientMessageHandler/ClientMessageParser.cc
    ${REPO_ROOT}/backend/src/virtualRenderer/ClientMessageHandler/HomePageEventParser/HomePageEventParser.cc
    ${REPO_ROOT}/backend/src/virtualRenderer/ClientMessageHandler/DebatePageEventParser/DebatePageEventParser.cc
    ${REPO_ROOT}/backend/src/virtualRenderer/ClientMessageHandler/ErrorPageEventParser/ErrorPageEventParser.cc
    ${REPO_ROOT}/backend/src/virtualRenderer/ClientMessageHandler/LoginPageEventParser/LoginPageEventParser.cc
)

# --- Add handler include paths ---
include_directories(
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/DebateHandler
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/MoveUserHandler
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/AddClaimHandler
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/ChallengeHandler
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/DeleteClaimHandler
    ${REPO_ROOT}/backend/src/debateModerator
)

# --- Virtual renderer/include paths ---
include_directories(
    ${REPO_ROOT}/backend/src/virtualRenderer/LayoutGenerator
    ${REPO_ROOT}/backend/src/virtualRenderer/LayoutGenerator/pages/debatePage/StepView
    ${REPO_ROOT}/backend/src/virtualRenderer/LayoutGenerator/pages/debatePage/FullDebateView
    ${REPO_ROOT}/backend/src/database/virtualrenderer
    ${REPO_ROOT}/backend/src/debateModerator/buildResponse/debatePageResponse
    ${REPO_ROOT}/backend/src/debateModerator/buildResponse/homePageResponse
    ${REPO_ROOT}/backend/src/debateModerator/buildResponse/loginPageResponse
    ${REPO_ROOT}/backend/src/virtualRenderer/utils
    # httplib.h, for parseCookie.h (ClientMessageParser reads the session cookie).
    ${REPO_ROOT}/backend/src/server
)

# --- Shared link libraries ---
set(COMMON_LIBS
    ${VCPKG_INSTALLED}/lib/libgtest.a
    ${VCPKG_INSTALLED}/lib/manual-link/libgtest_main.a
    ${VCPKG_INSTALLED}/lib/libgmock.a
    ${VCPKG_INSTALLED}/lib/manual-link/libgmock_main.a
    -Wl,--start-group
    ${VCPKG_INSTALLED}/lib/libprotobuf.a
    ${VCPKG_INSTALLED}/lib/libutf8_range.a
    ${VCPKG_INSTALLED}/lib/libutf8_validity.a
    ${ABSL_LIBS}
    dbghelp
    -Wl,--end-group
    ${VCPKG_INSTALLED}/lib/libssl.a
    ${VCPKG_INSTALLED}/lib/libcrypto.a
    crypt32
    ${VCPKG_INSTALLED}/lib/libsqlite3.a
    ${VCPKG_INSTALLED}/lib/libzs.a
    ws2_32
)

# ============================================================
# SCENARIO TEST — .pbtxt-driven scenarios + JSON page generation
# ============================================================
set(SCENARIO_TEST_SOURCES
    ${CMAKE_SOURCE_DIR}/tests/test_scenario_runner.cc
    ${CMAKE_SOURCE_DIR}/tests/test_step_view_layout.cc
    ${CMAKE_SOURCE_DIR}/tests/test_challenge_propagation.cc
)

add_executable(debate_simulation
    ${SCENARIO_TEST_SOURCES}
    ${DB_SOURCES}
    ${MODERATOR_SOURCES}
    ${RENDERER_SOURCES}
    ${PB_SRC}
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/DebateHandler/DebateHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/MoveUserHandler/MoveUserHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/AddClaimHandler/AddClaimHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/ChallengeHandler/ChallengeHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/EndorseHandler/EndorseHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/DeleteClaimHandler/DeleteClaimHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/EditClaimHandler/EditClaimHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/ConnectClaimsHandler/ConnectClaimsHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/ModifyClaimHandler/ModifyClaimHandler.cc
    # Dispatched from DebateModerator, so every target that links the moderator
    # needs it -- and it drags in the chat and the shared model client.
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/ChatHandler/ChatHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/BriefHandler/BriefHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/AiAuthorHandler/AiAuthorHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/TutorialHandler/TutorialHandler.cc
    ${REPO_ROOT}/backend/src/utils/TutorialLibrary.cc
    ${REPO_ROOT}/backend/src/utils/BasisRegistry.cc
    ${REPO_ROOT}/backend/src/utils/ExtractedDebateBuilder.cc
    ${REPO_ROOT}/backend/src/utils/ConnectionsDebateBuilder.cc
    ${REPO_ROOT}/backend/src/utils/DebateChat.cc
    ${REPO_ROOT}/backend/src/utils/DebateBrief.cc
    ${REPO_ROOT}/backend/src/utils/DebateGenerator.cc
    ${REPO_ROOT}/backend/src/utils/GeneratedDebateBuilder.cc
    ${REPO_ROOT}/backend/src/utils/ScenarioImporter.cc
    ${REPO_ROOT}/backend/src/utils/UrlFetcher.cc
    ${REPO_ROOT}/backend/src/utils/AiJobs.cc
    ${REPO_ROOT}/backend/src/utils/DebateTextFormatter.cc
    ${REPO_ROOT}/backend/src/utils/LlmClient.cc
)
target_link_libraries(debate_simulation ${COMMON_LIBS})

# ============================================================
# Copy scenario .pbtxt files to build directory
# ============================================
# configure-time copy (one-time, at cmake configure step)
file(GLOB SCENARIO_FILES "${CMAKE_SOURCE_DIR}/scenarios/*.pbtxt")
file(COPY ${SCENARIO_FILES} DESTINATION "${CMAKE_BINARY_DIR}/scenarios" FILES_MATCHING PATTERN "*.pbtxt")

# add_custom_target to re-copy at build time when source pbtxt is newer
add_custom_target(copy_scenarios ALL
    COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_BINARY_DIR}/scenarios"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_SOURCE_DIR}/scenarios/ComprehensiveTest.pbtxt" "${CMAKE_BINARY_DIR}/scenarios/ComprehensiveTest.pbtxt"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_SOURCE_DIR}/scenarios/GlobalWarmingHoaxDebate.pbtxt" "${CMAKE_BINARY_DIR}/scenarios/GlobalWarmingHoaxDebate.pbtxt"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_SOURCE_DIR}/scenarios/SeaLevelDebate.pbtxt" "${CMAKE_BINARY_DIR}/scenarios/SeaLevelDebate.pbtxt"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_SOURCE_DIR}/scenarios/TestA.pbtxt" "${CMAKE_BINARY_DIR}/scenarios/TestA.pbtxt"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_SOURCE_DIR}/scenarios/UndercutTest.pbtxt" "${CMAKE_BINARY_DIR}/scenarios/UndercutTest.pbtxt"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_SOURCE_DIR}/scenarios/FauciCase.pbtxt" "${CMAKE_BINARY_DIR}/scenarios/FauciCase.pbtxt"
    COMMENT "Copying scenario .pbtxt files to build directory"
    SOURCES "${CMAKE_SOURCE_DIR}/scenarios/ComprehensiveTest.pbtxt"
                "${CMAKE_SOURCE_DIR}/scenarios/GlobalWarmingHoaxDebate.pbtxt"
                "${CMAKE_SOURCE_DIR}/scenarios/SeaLevelDebate.pbtxt"
                "${CMAKE_SOURCE_DIR}/scenarios/TestA.pbtxt"
                "${CMAKE_SOURCE_DIR}/scenarios/UndercutTest.pbtxt"
                "${CMAKE_SOURCE_DIR}/scenarios/FauciCase.pbtxt"
)
add_dependencies(debate_simulation copy_scenarios)

# ============================================================
# IMPORT TOOL — import_debate_tool: replay a .pbtxt scenario into a live DB
# ============================================================
# Standalone CLI, not a gtest binary — link protobuf/sqlite directly and skip
# gtest/gmock (COMMON_LIBS pulls in libgtest_main.a, which defines its own main()).
set(IMPORT_TOOL_LIBS
    -Wl,--start-group
    ${VCPKG_INSTALLED}/lib/libprotobuf.a
    ${VCPKG_INSTALLED}/lib/libutf8_range.a
    ${VCPKG_INSTALLED}/lib/libutf8_validity.a
    ${ABSL_LIBS}
    dbghelp
    -Wl,--end-group
    # UrlFetcher compiles httplib with TLS, so every target that includes it
    # needs OpenSSL -- not just the gtest binaries. This list did not, and the
    # tool targets stopped linking the moment UrlFetcher joined their sources.
    ${VCPKG_INSTALLED}/lib/libssl.a
    ${VCPKG_INSTALLED}/lib/libcrypto.a
    crypt32
    ${VCPKG_INSTALLED}/lib/libsqlite3.a
    ${VCPKG_INSTALLED}/lib/libzs.a
    ws2_32
)

add_executable(import_debate_tool
    ${CMAKE_SOURCE_DIR}/tools/import_debate_tool.cc
    ${DB_SOURCES}
    ${MODERATOR_SOURCES}
    ${REPO_ROOT}/backend/src/debateModerator/buildResponse/debatePageResponse/BuildCollection.cc
    ${PB_SRC}
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/DebateHandler/DebateHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/MoveUserHandler/MoveUserHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/AddClaimHandler/AddClaimHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/ChallengeHandler/ChallengeHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/EndorseHandler/EndorseHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/DeleteClaimHandler/DeleteClaimHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/EditClaimHandler/EditClaimHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/ConnectClaimsHandler/ConnectClaimsHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/ModifyClaimHandler/ModifyClaimHandler.cc
    # Dispatched from DebateModerator, so every target that links the moderator
    # needs it -- and it drags in the chat and the shared model client.
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/ChatHandler/ChatHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/BriefHandler/BriefHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/AiAuthorHandler/AiAuthorHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/TutorialHandler/TutorialHandler.cc
    ${REPO_ROOT}/backend/src/utils/TutorialLibrary.cc
    ${REPO_ROOT}/backend/src/utils/BasisRegistry.cc
    ${REPO_ROOT}/backend/src/utils/ExtractedDebateBuilder.cc
    ${REPO_ROOT}/backend/src/utils/ConnectionsDebateBuilder.cc
    ${REPO_ROOT}/backend/src/utils/DebateChat.cc
    ${REPO_ROOT}/backend/src/utils/DebateBrief.cc
    ${REPO_ROOT}/backend/src/utils/DebateGenerator.cc
    ${REPO_ROOT}/backend/src/utils/GeneratedDebateBuilder.cc
    ${REPO_ROOT}/backend/src/utils/ScenarioImporter.cc
    ${REPO_ROOT}/backend/src/utils/UrlFetcher.cc
    ${REPO_ROOT}/backend/src/utils/AiJobs.cc
    ${REPO_ROOT}/backend/src/utils/DebateTextFormatter.cc
    ${REPO_ROOT}/backend/src/utils/LlmClient.cc
)
target_link_libraries(import_debate_tool ${IMPORT_TOOL_LIBS})

# Read-only: where a debate's record runs one way (OneSided.h), part by part.
add_executable(onesided_report
    ${CMAKE_SOURCE_DIR}/tools/onesided_report.cc
    ${REPO_ROOT}/backend/src/virtualRenderer/LayoutGenerator/pages/debatePage/FullDebateView/FullDebatePageInfoParser.cc
    ${DB_SOURCES}
    ${MODERATOR_SOURCES}
    ${REPO_ROOT}/backend/src/debateModerator/buildResponse/debatePageResponse/BuildCollection.cc
    ${PB_SRC}
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/DebateHandler/DebateHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/MoveUserHandler/MoveUserHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/AddClaimHandler/AddClaimHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/ChallengeHandler/ChallengeHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/EndorseHandler/EndorseHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/DeleteClaimHandler/DeleteClaimHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/EditClaimHandler/EditClaimHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/ConnectClaimsHandler/ConnectClaimsHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/ModifyClaimHandler/ModifyClaimHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/ChatHandler/ChatHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/BriefHandler/BriefHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/AiAuthorHandler/AiAuthorHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/TutorialHandler/TutorialHandler.cc
    ${REPO_ROOT}/backend/src/utils/TutorialLibrary.cc
    ${REPO_ROOT}/backend/src/utils/BasisRegistry.cc
    ${REPO_ROOT}/backend/src/utils/ExtractedDebateBuilder.cc
    ${REPO_ROOT}/backend/src/utils/ConnectionsDebateBuilder.cc
    ${REPO_ROOT}/backend/src/utils/DebateChat.cc
    ${REPO_ROOT}/backend/src/utils/DebateBrief.cc
    ${REPO_ROOT}/backend/src/utils/DebateGenerator.cc
    ${REPO_ROOT}/backend/src/utils/GeneratedDebateBuilder.cc
    ${REPO_ROOT}/backend/src/utils/ScenarioImporter.cc
    ${REPO_ROOT}/backend/src/utils/UrlFetcher.cc
    ${REPO_ROOT}/backend/src/utils/AiJobs.cc
    ${REPO_ROOT}/backend/src/utils/DebateTextFormatter.cc
    ${REPO_ROOT}/backend/src/utils/LlmClient.cc
)
target_link_libraries(onesided_report ${IMPORT_TOOL_LIBS})


# ============================================================
# UNIT TESTS — debate_tests (DebateEventTest + PropagationTest + EnterDebateMembersTest)
# ============================================================
set(UNIT_TEST_SOURCES
    ${CMAKE_SOURCE_DIR}/tests/test_debate_create.cc
    ${CMAKE_SOURCE_DIR}/tests/test_enter_debate_members.cc
    ${CMAKE_SOURCE_DIR}/tests/test_challenge_propagation.cc
    ${CMAKE_SOURCE_DIR}/tests/test_step_view_layout.cc
    ${CMAKE_SOURCE_DIR}/tests/test_move_log.cc
    ${CMAKE_SOURCE_DIR}/tests/test_status_engine.cc
    ${CMAKE_SOURCE_DIR}/tests/test_relation_builder.cc
    ${CMAKE_SOURCE_DIR}/tests/test_llm_client.cc
    ${CMAKE_SOURCE_DIR}/tests/test_debate_text_formatter.cc
    ${CMAKE_SOURCE_DIR}/tests/test_chat.cc
    ${CMAKE_SOURCE_DIR}/tests/test_generated_debate_builder.cc
    ${CMAKE_SOURCE_DIR}/tests/test_url_fetcher.cc
    ${CMAKE_SOURCE_DIR}/tests/test_tutorial_library.cc
    ${CMAKE_SOURCE_DIR}/tests/test_basis_registry.cc
    ${CMAKE_SOURCE_DIR}/tests/test_extracted_debate_builder.cc
    ${CMAKE_SOURCE_DIR}/tests/test_connections_debate_builder.cc
    ${CMAKE_SOURCE_DIR}/tests/test_session_token.cc
    ${CMAKE_SOURCE_DIR}/tests/test_accounts.cc
    ${CMAKE_SOURCE_DIR}/tests/test_import.cc
    ${CMAKE_SOURCE_DIR}/tests/test_activity.cc
    ${CMAKE_SOURCE_DIR}/tests/test_brief_focus.cc
    ${CMAKE_SOURCE_DIR}/tests/test_onesided.cc
    ${CMAKE_SOURCE_DIR}/tests/test_duel.cc
)

add_executable(debate_tests
    ${UNIT_TEST_SOURCES}
    ${DB_SOURCES}
    # MoveLogger hangs off event dispatch, so the move-log tests drive real
    # DebateEvents through DebateModerator rather than calling handlers
    # directly -- which needs the moderator and the response generators it
    # builds pages with.
    ${MODERATOR_SOURCES}
    ${RENDERER_SOURCES}
    ${PB_SRC}
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/DebateHandler/DebateHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/MoveUserHandler/MoveUserHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/AddClaimHandler/AddClaimHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/ChallengeHandler/ChallengeHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/EndorseHandler/EndorseHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/DeleteClaimHandler/DeleteClaimHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/EditClaimHandler/EditClaimHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/ConnectClaimsHandler/ConnectClaimsHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/ModifyClaimHandler/ModifyClaimHandler.cc
    # Dispatched from DebateModerator, so every target that links the moderator
    # needs it -- and it drags in the chat and the shared model client.
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/ChatHandler/ChatHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/BriefHandler/BriefHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/AiAuthorHandler/AiAuthorHandler.cc
    ${REPO_ROOT}/backend/src/debateModerator/event-handlers/TutorialHandler/TutorialHandler.cc
    ${REPO_ROOT}/backend/src/utils/TutorialLibrary.cc
    ${REPO_ROOT}/backend/src/utils/BasisRegistry.cc
    ${REPO_ROOT}/backend/src/utils/ExtractedDebateBuilder.cc
    ${REPO_ROOT}/backend/src/utils/ConnectionsDebateBuilder.cc
    ${REPO_ROOT}/backend/src/utils/DebateChat.cc
    ${REPO_ROOT}/backend/src/utils/DebateBrief.cc
    ${REPO_ROOT}/backend/src/utils/DebateGenerator.cc
    ${REPO_ROOT}/backend/src/utils/GeneratedDebateBuilder.cc
    ${REPO_ROOT}/backend/src/utils/ScenarioImporter.cc
    ${REPO_ROOT}/backend/src/utils/UrlFetcher.cc
    ${REPO_ROOT}/backend/src/utils/AiJobs.cc
    ${REPO_ROOT}/backend/src/utils/DebateTextFormatter.cc
    ${REPO_ROOT}/backend/src/utils/LlmClient.cc
    ${REPO_ROOT}/backend/src/utils/SessionToken.cc
)
target_link_libraries(debate_tests ${COMMON_LIBS})

# ============================================================
# CTest integration
# ============================================================
enable_testing()

add_test(NAME UnitTests COMMAND debate_tests)
add_test(NAME Scenario COMMAND debate_simulation)
