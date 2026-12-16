#pragma once

#include <string>

namespace sis {

// Very small file logger.
//
// Each line looks like:
//   2026-12-15 01:23:45 [INFO ] add: student 1001 inserted (commit)
//
// The file is taken from the SIS_LOG_FILE environment variable, default
// "logs/sis.log" (inside the container: /home/sis/logs/sis.log).
// If the file cannot be opened the program keeps working; logging is then
// skipped, because a logging problem must not stop a database operation.
namespace logger {

enum class Level { Info, Warn, Error };

// Optional: choose the file explicitly (used by the tests).
void setFile(const std::string& path);

// Path of the current log file.
std::string file();

void write(Level level, const std::string& message);

inline void info(const std::string& message) { write(Level::Info, message); }
inline void warn(const std::string& message) { write(Level::Warn, message); }
inline void error(const std::string& message) { write(Level::Error, message); }

}  // namespace logger
}  // namespace sis
