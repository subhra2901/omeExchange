#include "ome/logger.hpp"

#include <atomic>
#include <chrono>
#include <filesystem>
#include <iostream>
#include <spdlog/async.h>
#include <spdlog/sinks/basic_file_sink.h>
#include <spdlog/sinks/stdout_color_sinks.h>

namespace ome {
// Static variables
static std::atomic<bool> initialized_{false};
static std::atomic<bool> is_test_mode_{false};

// LogStream implementation
LogStream::LogStream(spdlog::logger *logger, spdlog::level::level_enum level,
                     const char *file, int line, const char *func)
    : logger_(logger), level_(level), file_(file), line_(line), func_(func) {}

LogStream::~LogStream() {
  if (logger_ && logger_->should_log(level_)) {
    logger_->log(spdlog::source_loc(file_, line_, func_), level_, oss_.str());
  }
}

void Logger::init(const std::string &level_str, bool is_test) {
  // Prevent double initialization
  if (initialized_.load()) {
    return;
  }

  auto log_level = spdlog::level::from_str(level_str);
  is_test_mode_.store(is_test);

  // 8192 items in the queue, 1 thread for logging
  spdlog::init_thread_pool(8192, 1);

  // Timestamp for folder name
  auto now = std::chrono::system_clock::now();
  auto now_time_t = std::chrono::system_clock::to_time_t(now);
  std::tm now_tm;

#ifdef _WIN32
  localtime_s(&now_tm, &now_time_t);
#else
  localtime_r(&now_time_t, &now_tm);
#endif

  char time_str[64];
  std::strftime(time_str, sizeof(time_str), "%Y-%m-%d_%H-%M-%S", &now_tm);

  // Create directory: logs/test/ or logs/ depending on mode
  std::filesystem::path log_base = "logs";
  if (is_test) {
    log_base = log_base / "test";
  }
  std::filesystem::path log_dir = log_base / time_str;

  std::error_code ec;
  std::filesystem::create_directories(log_dir, ec);
  if (ec) {
    std::cerr << "Failed to create log directory: " << ec.message()
              << std::endl;
    return;
  }

  auto logfile = log_dir / (is_test ? "ome_test.log" : "ome.log");

  // Create sinks
  std::vector<spdlog::sink_ptr> sinks;

  // File sink with ANSI colors preserved
  auto file_sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(
      logfile.string(), true);
  // Use pattern: timestamp [level] [thread] file:line function - message
  file_sink->set_pattern("%Y-%m-%d %H:%M:%S.%e [%^%l%$] [t%t] %s:%# %! - %v");
  file_sink->set_level(log_level);
  sinks.push_back(file_sink);

  // Console sink with colors
  auto console_sink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
  console_sink->set_pattern(
      "%Y-%m-%d %H:%M:%S.%e [%^%l%$] [t%t] %s:%# %! - %v");
  console_sink->set_level(spdlog::level::warn); // Console shows warn and above
  sinks.push_back(console_sink);

  // Create async logger
  auto logger = std::make_shared<spdlog::async_logger>(
      "ome_logger", sinks.begin(), sinks.end(), spdlog::thread_pool(),
      spdlog::async_overflow_policy::block);

  logger->set_level(log_level);

  std::cout << "Initialized logger with log level: " << level_str;
  if (is_test) {
    std::cout << " (TEST MODE)";
  }
  std::cout << std::endl;

  spdlog::set_default_logger(logger);
  spdlog::flush_every(std::chrono::seconds(1));
  spdlog::flush_on(spdlog::level::trace);

  initialized_.store(true);
}

std::shared_ptr<spdlog::logger> Logger::get() {
  auto logger = spdlog::default_logger();
  if (!logger && !initialized_.load()) {
    // Lazy initialization if not yet initialized
    init();
    logger = spdlog::default_logger();
  }
  return logger;
}

void Logger::shutdown() {
  if (initialized_.load()) {
    spdlog::drop_all();
    spdlog::shutdown();
    initialized_.store(false);
  }
}

bool Logger::is_initialized() { return initialized_.load(); }
} // namespace ome
