cmake_minimum_required(VERSION 3.14)
project(RiskEngine)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# vcpkg toolchain handles SQLite3 and CURL on Windows
# On Linux: sudo apt install libsqlite3-dev libcurl4-openssl-dev
find_package(Threads REQUIRED)
find_package(SQLite3  REQUIRED)
find_package(CURL     REQUIRED)

include_directories(include)

add_executable(risk_engine
    src/main.cpp
    src/transaction_parser.cpp
    src/var_calculator.cpp
    src/compliance_engine.cpp
    src/ai_bridge.cpp
    src/websocket_server.cpp
    src/database.cpp
)

target_link_libraries(risk_engine
    Threads::Threads
    SQLite::SQLite3
    CURL::libcurl
)

# Windows: link ws2_32 for Winsock (socket API)
if(WIN32)
    target_link_libraries(risk_engine ws2_32)
endif()

target_compile_options(risk_engine PRIVATE -O2 -Wall)
