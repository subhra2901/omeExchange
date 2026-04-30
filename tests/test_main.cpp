#include <gtest/gtest.h>
#include "ome/logger.hpp"
#include <iostream>
#include <string_view>

// 1. Define the custom listener class right before main()
class SpdlogTestListener : public ::testing::EmptyTestEventListener {
    void OnTestStart(const ::testing::TestInfo& test_info) override {
        OME_INFO << "Test Start: " << test_info.test_suite_name() << "." << test_info.name();
    }

    void OnTestPartResult(const ::testing::TestPartResult& test_part_result) override {
        if (test_part_result.failed()) {
            OME_ERROR << "Test Failed in " << test_part_result.file_name() 
                      << ":" << test_part_result.line_number() << "\n" 
                      << test_part_result.summary();
        }
    }

    void OnTestEnd(const ::testing::TestInfo& test_info) override {
        if (test_info.result()->Passed()) {
            OME_INFO << "Test Passed: " << test_info.test_suite_name() << "." << test_info.name();
        }
    }
};

int main(int argc, char **argv) {
    // 1. Initialize Google Test
    ::testing::InitGoogleTest(&argc, argv);

    std::string log_level = "info"; // Default log level
    for (int i = 1; i < argc; ++i) {
        std::string_view arg(argv[i]);
        // Using C++20 starts_with
        if (arg.starts_with("--log-level=")) {
            log_level = std::string(arg.substr(12)); 
        } else if (arg == "--log" && i + 1 < argc) {
            log_level = argv[++i];
        }
    }
    // 2. Initialize our logging engine in TEST mode
    try {
        ome::Logger::init(log_level, true);  // true = test mode
        OME_INFO << "=========================================";
        OME_INFO << "Starting OME Unit Test Suite";
        OME_INFO << "=========================================";
    } catch (const std::exception& e) {
        std::cerr << "CRITICAL: Failed to initialize test logger: " << e.what() << "\n";
        return 1;
    }

    ::testing::TestEventListeners& listeners = ::testing::UnitTest::GetInstance()->listeners();

    delete listeners.Release(listeners.default_result_printer());

    listeners.Append(new SpdlogTestListener);
    // 3. Run all the tests
    int result = RUN_ALL_TESTS();
    
    // 4. Force flush the async queue to disk before the test runner exits
    ome::Logger::shutdown();
    
    return result;
}