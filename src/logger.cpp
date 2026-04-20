#include "ome/logger.hpp"

#include <mutex>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/sinks/basic_file_sink.h>
#include <spdlog/async.h>
#include <filesystem>
#include <chrono>
#include <iostream>

namespace ome
{
    void Logger::init(const std::string& level_str)
    {
        auto log_level = spdlog::level::from_str(level_str);
        //8192 items in the queue, 1 thread for logging, and a single sink that writes to both console and file.
        spdlog::init_thread_pool(8192, 1);

        //timestamp for folder name
        auto now = std::chrono::system_clock::now();
        auto now_time_t = std::chrono::system_clock::to_time_t(now);
        std::tm now_tm;

        //Thread safe way to convert time_t to tm
        #ifdef _WIN32
            localtime_s(&now_tm, &now_time_t);
        #else
            localtime_r(&now_time_t, &now_tm);
        #endif

        char time_str[64];
        std::strftime(time_str, sizeof(time_str), "%Y-%m-%d_%H-%M-%S", &now_tm);

        // 2. Create directory structure: logs/YYYY-MM-DD_HH-MM-SS/
        std::filesystem::path log_dir = std::filesystem::path("logs") / time_str;
        std::error_code ec;
        std::filesystem::create_directories(log_dir, ec);
        if (ec) {
            std::cerr << "Failed to create log directory: " << ec.message() << std::endl;
            return; 
        }

        auto logfile = log_dir / "ome.log";

        // 3. Create sinks for console and file output.
        std::vector<spdlog::sink_ptr> sinks;

        // File sink :: logs everything to a file.
        auto file_sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(logfile.string(), true);
        file_sink->set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%l] %v");
        file_sink->set_level(log_level); // Log everything to file.
        sinks.push_back(file_sink);

        // Console sink :: logs only warnings and above to the console.
        auto console_sink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
        console_sink->set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%l] %v");
        console_sink->set_level(spdlog::level::warn); // Log only warnings and above to console.
        sinks.push_back(console_sink);

        // 4. Create the asynchronous logger with the defined sinks.
        auto logger = std::make_shared<spdlog::async_logger>("ome_logger", sinks.begin(), sinks.end(), spdlog::thread_pool(), spdlog::async_overflow_policy::block);
       
        logger->set_level(log_level); // Set logger to log everything (sinks will filter based on their own levels).
        std::cout << "Initialized logger with log level: " << level_str << std::endl;
        spdlog::set_default_logger(logger);
        
        // NEW: Force the async queue to flush to the file every 1 second
        spdlog::flush_every(std::chrono::seconds(1));
        // Force immediate flush on Trace (every message)
        spdlog::flush_on(spdlog::level::trace);
        
        spdlog::set_pattern("[%Y-%m-%d %H:%M:%S.%f] [%t] [%^%l%$] %v");
    }

    std::shared_ptr<spdlog::logger> Logger::get()
    {
        return spdlog::default_logger();
    }
}

