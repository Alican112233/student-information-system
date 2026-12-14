#include "logger.hpp"

#include <chrono>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace sis {
namespace logger {

namespace {

std::string& currentFile() {
    static std::string path = [] {
        const char* env = std::getenv("SIS_LOG_FILE");
        return std::string(env != nullptr && *env != '\0' ? env : "logs/sis.log");
    }();
    return path;
}

const char* levelName(Level level) {
    switch (level) {
        case Level::Info: return "INFO ";
        case Level::Warn: return "WARN ";
        case Level::Error: return "ERROR";
    }
    return "?";
}

std::string timestamp() {
    const std::time_t now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
    std::tm tm{};
    localtime_r(&now, &tm);
    std::ostringstream out;
    out << std::put_time(&tm, "%Y-%m-%d %H:%M:%S");
    return out.str();
}

}  // namespace

void setFile(const std::string& path) { currentFile() = path; }

std::string file() { return currentFile(); }

void write(Level level, const std::string& message) {
    const std::filesystem::path path(currentFile());
    std::error_code ec;
    if (path.has_parent_path()) {
        std::filesystem::create_directories(path.parent_path(), ec);
    }
    std::ofstream out(path, std::ios::app);
    if (!out) {
        return;  // never fail a command because of logging
    }
    out << timestamp() << " [" << levelName(level) << "] " << message << "\n";
}

}  // namespace logger
}  // namespace sis
