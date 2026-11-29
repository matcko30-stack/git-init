# Модульні тести на GoogleTest.
# Кожен тест створює власну файлову тестову БД з контрольованими даними.
add_executable(event_tests
    TestFixture.h
    test_business_rules.cpp
    test_patterns.cpp
    test_repository.cpp
    test_transactions.cpp
    test_errors_reports.cpp
)
target_link_libraries(event_tests PRIVATE eventcore eventmgr_options GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(event_tests
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
    DISCOVERY_MODE PRE_TEST)
