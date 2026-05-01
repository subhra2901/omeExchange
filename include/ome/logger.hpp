#define SPDLOG_ACTIVE_LEVEL SPDLOG_LEVEL_TRACE
#pragma once
#include <memory>
#include <spdlog/spdlog.h>
#include <sstream>
#include <string>

namespace ome {
// Forward declaration
class Logger;

// Stream-like logger that supports << operator
class LogStream {
public:
  LogStream(spdlog::logger *logger, spdlog::level::level_enum level,
            const char *file, int line, const char *func);
  ~LogStream();

  // Template variadic print that handles multiple arguments
  template <typename T> LogStream &operator<<(const T &value) {
    oss_ << value;
    return *this;
  }

  // Specialization for const char* to handle string literals
  LogStream &operator<<(const char *value) {
    oss_ << value;
    return *this;
  }

  // Specialization for std::string
  LogStream &operator<<(const std::string &value) {
    oss_ << value;
    return *this;
  }

private:
  spdlog::logger *logger_;
  spdlog::level::level_enum level_;
  std::ostringstream oss_;
  const char *file_;
  int line_;
  const char *func_;
};

class Logger {
public:
  static void init(const std::string &level_str = "info", bool is_test = false);
  static std::shared_ptr<spdlog::logger> get();
  static void shutdown();
  static bool is_initialized();
};
} // namespace ome

// Streaming-style logging macros (like cout/cin)
#define OME_LOG                                                                \
  ome::LogStream(ome::Logger::get().get(), spdlog::level::info, __FILE__,      \
                 __LINE__, __FUNCTION__)
#define OME_INFO                                                               \
  ome::LogStream(ome::Logger::get().get(), spdlog::level::info, __FILE__,      \
                 __LINE__, __FUNCTION__)
#define OME_ERROR                                                              \
  ome::LogStream(ome::Logger::get().get(), spdlog::level::err, __FILE__,       \
                 __LINE__, __FUNCTION__)
#define OME_WARN                                                               \
  ome::LogStream(ome::Logger::get().get(), spdlog::level::warn, __FILE__,      \
                 __LINE__, __FUNCTION__)
#define OME_DEBUG                                                              \
  ome::LogStream(ome::Logger::get().get(), spdlog::level::debug, __FILE__,     \
                 __LINE__, __FUNCTION__)
#define OME_TRACE                                                              \
  ome::LogStream(ome::Logger::get().get(), spdlog::level::trace, __FILE__,     \
                 __LINE__, __FUNCTION__)