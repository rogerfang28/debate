# build commands:
# cd C:\Users\yunch\Important\Project\debate\backend
# cmake -S . -B build
# cmake --build build -j


cmake_minimum_required(VERSION 3.20)
project(DebateServer LANGUAGES CXX)

# Embed git commit hash
execute_process(
    COMMAND git log -1 --format=%h
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}/..
    OUTPUT_VARIABLE GIT_COMMIT_HASH
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET
)
add_definitions(-DGIT_COMMIT_HASH="${GIT_COMMIT_HASH}")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(BUILD_SHARED_LIBS OFF)
set(Protobuf_USE_STATIC_LIBS ON)
set(ZLIB_USE_STATIC_LIBS ON)

add_compile_options(-Wno-deprecated -Wno-unused-variable -Wno-sign-compare)

# -D flags
add_definitions(-D_WIN32_WINNT=0x0A00)
add_definitions(-DWIN32_LEAN_AND_MEAN)
add_definitions(-DNOMINMAX)
add_definitions(-DCPPHTTPLIB_OPENSSL_SUPPORT)


# -I flags
include_directories(
    ${CMAKE_SOURCE_DIR}/src/server
    ${CMAKE_SOURCE_DIR}/src/virtualRenderer
    ${CMAKE_SOURCE_DIR}/src/main
    ${CMAKE_SOURCE_DIR}/../src/gen/cpp
    ${CMAKE_SOURCE_DIR}/../third_party/vcpkg/installed/x64-mingw-static/include
)


set(SRC_FILES

    ${CMAKE_SOURCE_DIR}/src/utils/Log.cc
    # ${CMAKE_SOURCE_DIR}/src/debate/main/EventHandler.cc
    ${CMAKE_SOURCE_DIR}/src/debateModerator/DebateModerator.cc
    ${CMAKE_SOURCE_DIR}/src/virtualRenderer/virtualRenderer.cc
    ${CMAKE_SOURCE_DIR}/src/virtualRenderer/MiddleendRequestHandler.cc
    
    # event handlers
    ${CMAKE_SOURCE_DIR}/src/debateModerator/event-handlers/DebateHandler/DebateHandler.cc

    ${CMAKE_SOURCE_DIR}/src/debateModerator/event-handlers/MoveUserHandler/MoveUserHandler.cc

    ${CMAKE_SOURCE_DIR}/src/debateModerator/event-handlers/AddClaimHandler/AddClaimHandler.cc
    
    ${CMAKE_SOURCE_DIR}/src/debateModerator/event-handlers/DeleteClaimHandler/DeleteClaimHandler.cc

    ${CMAKE_SOURCE_DIR}/src/debateModerator/event-handlers/EditClaimHandler/EditClaimHandler.cc

    ${CMAKE_SOURCE_DIR}/src/debateModerator/event-handlers/ConnectClaimsHandler/ConnectClaimsHandler.cc

    ${CMAKE_SOURCE_DIR}/src/debateModerator/event-handlers/ChallengeHandler/ChallengeHandler.cc
    ${CMAKE_SOURCE_DIR}/src/debateModerator/event-handlers/EndorseHandler/EndorseHandler.cc

    ${CMAKE_SOURCE_DIR}/src/virtualRenderer/ClientMessageHandler/LoginPageEventParser/LoginPageEventParser.cc

    ${CMAKE_SOURCE_DIR}/src/debateModerator/event-handlers/ModifyClaimHandler/ModifyClaimHandler.cc
    ${CMAKE_SOURCE_DIR}/src/debateModerator/event-handlers/ChatHandler/ChatHandler.cc
    ${CMAKE_SOURCE_DIR}/src/debateModerator/event-handlers/BriefHandler/BriefHandler.cc
    ${CMAKE_SOURCE_DIR}/src/debateModerator/event-handlers/AiAuthorHandler/AiAuthorHandler.cc
    ${CMAKE_SOURCE_DIR}/src/debateModerator/event-handlers/TutorialHandler/TutorialHandler.cc
    ${CMAKE_SOURCE_DIR}/src/debateModerator/event-handlers/ImportHandler/ImportHandler.cc
    ${CMAKE_SOURCE_DIR}/src/utils/DebateImport.cc
    ${CMAKE_SOURCE_DIR}/src/utils/TutorialLibrary.cc
    ${CMAKE_SOURCE_DIR}/src/utils/BasisRegistry.cc
    ${CMAKE_SOURCE_DIR}/src/utils/ExtractedDebateBuilder.cc
    ${CMAKE_SOURCE_DIR}/src/utils/ConnectionsDebateBuilder.cc

    # build response
    ${CMAKE_SOURCE_DIR}/src/debateModerator/buildResponse/debatePageResponse/DebatePageResponseGenerator.cc
    ${CMAKE_SOURCE_DIR}/src/debateModerator/buildResponse/debatePageResponse/BuildCollection.cc
    ${CMAKE_SOURCE_DIR}/src/debateModerator/buildResponse/homePageResponse/HomePageResponseGenerator.cc
    ${CMAKE_SOURCE_DIR}/src/debateModerator/accounts/AccountService.cc
    ${CMAKE_SOURCE_DIR}/src/debateModerator/activity/ActivityLog.cc
    ${CMAKE_SOURCE_DIR}/src/utils/UsernamePolicy.cc

    # database communicators and utils
    ${CMAKE_SOURCE_DIR}/src/database/sqlite/databaseCommunicator.cc
    ${CMAKE_SOURCE_DIR}/src/virtualRenderer/utils/parseCookie.cc
    ${CMAKE_SOURCE_DIR}/src/virtualRenderer/utils/UserNameResolver.cc
    ${CMAKE_SOURCE_DIR}/src/utils/pathUtils.cpp
     ${CMAKE_SOURCE_DIR}/src/utils/DebateWrapper.cc
     ${CMAKE_SOURCE_DIR}/src/utils/GoogleJWTVerifier.cc
     ${CMAKE_SOURCE_DIR}/src/utils/PasswordHasher.cc
     ${CMAKE_SOURCE_DIR}/src/utils/SessionToken.cc
     ${CMAKE_SOURCE_DIR}/src/utils/LlmClient.cc
     ${CMAKE_SOURCE_DIR}/src/utils/DebateTextFormatter.cc
     ${CMAKE_SOURCE_DIR}/src/utils/DebateChat.cc
     ${CMAKE_SOURCE_DIR}/src/utils/DebateBrief.cc
     ${CMAKE_SOURCE_DIR}/src/utils/DebateGenerator.cc
     ${CMAKE_SOURCE_DIR}/src/utils/GeneratedDebateBuilder.cc
     ${CMAKE_SOURCE_DIR}/src/utils/ScenarioImporter.cc
     ${CMAKE_SOURCE_DIR}/src/utils/UrlFetcher.cc
     ${CMAKE_SOURCE_DIR}/src/utils/AiJobs.cc
     ${CMAKE_SOURCE_DIR}/src/utils/ClaimParserLLM.cc
    ${CMAKE_SOURCE_DIR}/src/database/sqlite/Database.cc
    ${CMAKE_SOURCE_DIR}/src/database/debate/UserDatabase.cc
    ${CMAKE_SOURCE_DIR}/src/database/debate/DebateDatabase.cc
    ${CMAKE_SOURCE_DIR}/src/database/debate/StatementDatabase.cc
    ${CMAKE_SOURCE_DIR}/src/database/debate/DebateMembersDatabase.cc
    ${CMAKE_SOURCE_DIR}/src/database/debate/LinkDatabase.cc
    ${CMAKE_SOURCE_DIR}/src/database/debate/MoveDatabase.cc
    ${CMAKE_SOURCE_DIR}/src/database/debate/ChatDatabase.cc
    ${CMAKE_SOURCE_DIR}/src/database/debate/BriefDatabase.cc
    ${CMAKE_SOURCE_DIR}/src/database/debate/ActivityDatabase.cc
    ${CMAKE_SOURCE_DIR}/src/moveLog/MoveLogger.cc
    ${CMAKE_SOURCE_DIR}/src/moveLog/MoveBackfill.cc
    ${CMAKE_SOURCE_DIR}/src/utils/RelationBuilder.cc
    ${CMAKE_SOURCE_DIR}/src/statusEngine/StatusEngine.cc
    ${CMAKE_SOURCE_DIR}/src/database/debate/DatabaseWrapper.cc
    ${CMAKE_SOURCE_DIR}/src/database/virtualrenderer/VRUserDatabase.cc

    # layout generators
    ${CMAKE_SOURCE_DIR}/src/virtualRenderer/LayoutGenerator/LayoutGenerator.cc
    ${CMAKE_SOURCE_DIR}/src/virtualRenderer/LayoutGenerator/ComponentGenerator.cc
    # page generators
    ${CMAKE_SOURCE_DIR}/src/virtualRenderer/LayoutGenerator/pages/homePage/HomePageGenerator.cc
    ${CMAKE_SOURCE_DIR}/src/virtualRenderer/LayoutGenerator/pages/homePage/HomePageInfoParser.cc
    ${CMAKE_SOURCE_DIR}/src/virtualRenderer/LayoutGenerator/pages/loginPage/LoginPageGenerator.cc
    ${CMAKE_SOURCE_DIR}/src/virtualRenderer/LayoutGenerator/pages/debatePage/SingleStatementView/SingleDebatePageGenerator.cc
    ${CMAKE_SOURCE_DIR}/src/virtualRenderer/LayoutGenerator/pages/debatePage/SingleStatementView/SingleDebatePageInfoParser.cc
    ${CMAKE_SOURCE_DIR}/src/virtualRenderer/LayoutGenerator/pages/debatePage/FullDebateView/FullDebatePageGenerator.cc
    ${CMAKE_SOURCE_DIR}/src/virtualRenderer/LayoutGenerator/pages/debatePage/FullDebateView/FullDebatePageInfoParser.cc
    ${CMAKE_SOURCE_DIR}/src/virtualRenderer/LayoutGenerator/pages/debatePage/StepView/StepView.cc
    ${CMAKE_SOURCE_DIR}/src/virtualRenderer/LayoutGenerator/pages/debatePage/BriefView/BriefView.cc
    ${CMAKE_SOURCE_DIR}/src/virtualRenderer/LayoutGenerator/pages/debatePage/DuelView/DuelView.cc
    ${CMAKE_SOURCE_DIR}/src/debateModerator/event-handlers/DuelHandler/DuelHandler.cc
    ${CMAKE_SOURCE_DIR}/src/virtualRenderer/LayoutGenerator/pages/errorPage/ErrorPageGenerator.cc

    # event parsers
    ${CMAKE_SOURCE_DIR}/src/virtualRenderer/ClientMessageHandler/ClientMessageParser.cc
    ${CMAKE_SOURCE_DIR}/src/virtualRenderer/ClientMessageHandler/HomePageEventParser/HomePageEventParser.cc
    ${CMAKE_SOURCE_DIR}/src/virtualRenderer/ClientMessageHandler/ErrorPageEventParser/ErrorPageEventParser.cc
    ${CMAKE_SOURCE_DIR}/src/virtualRenderer/ClientMessageHandler/DebatePageEventParser/DebatePageEventParser.cc
)


# generated protobuf files for c++
file(GLOB PB_SRC "${CMAKE_SOURCE_DIR}/../src/gen/cpp/*.pb.cc")
list(APPEND SRC_FILES ${PB_SRC})


# -L flags
set(CMAKE_PREFIX_PATH "${CMAKE_SOURCE_DIR}/../third_party/vcpkg/installed/x64-mingw-static")
link_directories(
    # ${CMAKE_SOURCE_DIR}/../third_party/vcpkg/installed/x64-mingw-dynamic/lib
    ${CMAKE_SOURCE_DIR}/../third_party/vcpkg/installed/x64-mingw-static/lib
)

# ABSL libraries
file(GLOB ABSL_LIBS
    "${CMAKE_SOURCE_DIR}/../third_party/vcpkg/installed/x64-mingw-static/lib/libabsl_*.a"
)

if(ABSL_LIBS)
    list(LENGTH ABSL_LIBS ABSL_COUNT)
    message(STATUS "✅ Found ${ABSL_COUNT} Abseil libs")
else()
    message(FATAL_ERROR "⚠️  No Abseil libs found")
endif()


# UTF8 library
file(GLOB UTF8_LIB
    "${CMAKE_SOURCE_DIR}/../third_party/vcpkg/installed/x64-mingw-static/lib/libutf8*.a"
)

if(NOT UTF8_LIB)
    message(FATAL_ERROR "No utf8_* static library found (libutf8*.a) in x64-mingw-static/lib")
endif()


add_executable(debate_server
    ${CMAKE_SOURCE_DIR}/src/server/main.cc
    ${SRC_FILES}
)

target_link_libraries(debate_server
    ${CMAKE_SOURCE_DIR}/../third_party/vcpkg/installed/x64-mingw-static/lib/libzs.a
    sqlite3
    # abseil_dll
    -Wl,--start-group
    dbghelp
    protobuf
    ${UTF8_LIB}
    ${ABSL_LIBS}
    -Wl,--end-group
    ${CMAKE_SOURCE_DIR}/../third_party/vcpkg/installed/x64-mingw-static/lib/libssl.a
    ${CMAKE_SOURCE_DIR}/../third_party/vcpkg/installed/x64-mingw-static/lib/libcrypto.a
    ws2_32
    crypt32
)

set_target_properties(debate_server PROPERTIES
    LINK_FLAGS "-mconsole"
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)