FetchContent_Declare(googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.tar.gz
    URL_HASH SHA256=7b42b4d6ed48810c5362c265a17faebe90dc2373c885e5216439d37927f02926
)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_executable(cicada_tests
    test_udp_socket.cpp
    test_mavlink_parser.cpp
)
target_link_libraries(cicada_tests PRIVATE cicada_core cicada_warnings GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(cicada_tests)
