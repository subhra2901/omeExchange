#define SPDLOG_ACTIVE_LEVEL SPDLOG_LEVEL_TRACE
#pragma once
#include <memory>
#include <spdlog/spdlog.h>
#include <string>
#include <sstream>

namespace ome
{
    // Forward declaration
    class Logger;

    // Stream-like logger that supports << operator
    class LogStream {
    public:
        LogStream(spdlog::logger* logger, spdlog::level::level_enum level);
        ~LogStream();

        // Template variadic print that handles multiple arguments
        template<typename T>
        LogStream& operator<<(const T& value) {
            oss_ << value;
            return *this;
        }

        // Specialization for const char* to handle string literals
        LogStream& operator<<(const char* value) {
            oss_ << value;
            return *this;
        }

        // Specialization for std::string
        LogStream& operator<<(const std::string& value) {
            oss_ << value;
            return *this;
        }

    private:
        spdlog::logger* logger_;
        spdlog::level::level_enum level_;
        std::ostringstream oss_;
    };

    class Logger
    {
    public:
        static void init(const std::string& level_str = "info", bool is_test = false);
        static std::shared_ptr<spdlog::logger> get();
        static void shutdown();
        static bool is_initialized();
    };
}

// Streaming-style logging macros (like cout/cin)
#define OME_LOG ome::LogStream(ome::Logger::get().get(), spdlog::level::info)
#define OME_INFO ome::LogStream(ome::Logger::get().get(), spdlog::level::info)
#define OME_ERROR ome::LogStream(ome::Logger::get().get(), spdlog::level::err)
#define OME_WARN ome::LogStream(ome::Logger::get().get(), spdlog::level::warn)
#define OME_DEBUG ome::LogStream(ome::Logger::get().get(), spdlog::level::debug)
#define OME_TRACE ome::LogStream(ome::Logger::get().get(), spdlog::level::trace)