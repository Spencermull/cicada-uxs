cmake_minimum_required(VERSION 3.20)
project(cicada LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
    message(FATAL_ERROR "cicada targets Linux. On Windows, build inside WSL2:  wsl make build")
endif()

option(CICADA_BUILD_TESTS "Build the GoogleTest unit tests" ON)

# ── Third-party: git submodules ──────────────────────────────
set(MAVLINK_INCLUDE_DIR  ${CMAKE_CURRENT_SOURCE_DIR}/third_party/mavlink)
set(CPPZMQ_INCLUDE_DIR   ${CMAKE_CURRENT_SOURCE_DIR}/third_party/cppzmq)

if(NOT EXISTS ${MAVLINK_INCLUDE_DIR}/ardupilotmega/mavlink.h OR NOT EXISTS ${CPPZMQ_INCLUDE_DIR}/zmq.hpp)
    message(FATAL_ERROR "Submodules missing. Run:  git submodule update --init --recursive")
endif()

# ── Third-party: system packages ─────────────────────────────
find_package(PkgConfig REQUIRED)
pkg_check_modules(ZeroMQ REQUIRED IMPORTED_TARGET libzmq) # apt: libzmq3-dev
find_package(Threads REQUIRED)

# ── Third-party: downloaded at configure time ────────────────
include(FetchContent)
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

FetchContent_Declare(nlohmann_json
    URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
    URL_HASH SHA256=d6c65aca6b1ed68e7a182f4757257b107ae403032760ed6ef121c9d55e81757d
)
FetchContent_MakeAvailable(nlohmann_json)

# ── cicada_core: headers + dependencies, shared by the app and the tests ──
add_library(cicada_core INTERFACE)
target_include_directories(cicada_core INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_include_directories(cicada_core SYSTEM INTERFACE   # SYSTEM: no warnings from vendored code
    ${MAVLINK_INCLUDE_DIR}
    ${CPPZMQ_INCLUDE_DIR}
)
target_link_libraries(cicada_core INTERFACE
    PkgConfig::ZeroMQ
    nlohmann_json::nlohmann_json
    Threads::Threads
)

# warnings for our own code only
add_library(cicada_warnings INTERFACE)
target_compile_options(cicada_warnings INTERFACE -Wall -Wextra -Wpedantic -Wshadow -Wconversion)

# ── Executable ───────────────────────────────────────────────
add_executable(cicada src/main.cpp)
target_link_libraries(cicada PRIVATE cicada_core cicada_warnings)

# ── Tests ────────────────────────────────────────────────────
if(CICADA_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
