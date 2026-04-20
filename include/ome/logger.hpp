#define SPDLOG_ACTIVE_LEVEL SPDLOG_LEVEL_TRACE
#pragma once
#include <memory>
#include <spdlog/spdlog.h>

namespace ome
{
    class Logger
    {
    public:
        static void init(const std::string& level_str = "info");
        static std::shared_ptr<spdlog::logger> get();
    };
}

// macro for  easy access to the logger instance.
#define OME_INFO(...)    SPDLOG_LOGGER_INFO(ome::Logger::get(), __VA_ARGS__)
#define OME_ERROR(...)   SPDLOG_LOGGER_ERROR(ome::Logger::get(), __VA_ARGS__)
#define OME_WARN(...)    SPDLOG_LOGGER_WARN(ome::Logger::get(), __VA_ARGS__)
#define OME_DEBUG(...)   SPDLOG_LOGGER_DEBUG(ome::Logger::get(), __VA_ARGS__)
#define OME_TRACE(...)   SPDLOG_LOGGER_TRACE(ome::Logger::get(), __VA_ARGS__)