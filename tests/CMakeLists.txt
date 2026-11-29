# Модульні тести на GoogleTest
add_executable(event_tests
    test_smoke.cpp
)
target_link_libraries(event_tests PRIVATE eventcore eventmgr_options GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(event_tests
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
    DISCOVERY_MODE PRE_TEST)
