#include "config.hpp"

#include <cstdlib>
#include <stdexcept>

namespace sis {

namespace {

std::string getEnv(const char* key, const char* fallback = nullptr) {
    const char* value = std::getenv(key);
    if (value != nullptr && *value != '\0') {
        return value;
    }
    if (fallback != nullptr) {
        return fallback;
    }
    throw std::runtime_error(std::string("Missing environment variable: ") + key);
}

// Quotes a value for a libpq connection string (handles spaces, quotes, backslashes).
std::string quote(const std::string& value) {
    std::string out = "'";
    for (char c : value) {
        if (c == '\'' || c == '\\') {
            out += '\\';
        }
        out += c;
    }
    out += "'";
    return out;
}

}  // namespace

DbConfig DbConfig::fromEnvironment() {
    DbConfig cfg;
    cfg.host = getEnv("DB_HOST", "localhost");
    cfg.port = getEnv("DB_PORT", "5432");
    cfg.name = getEnv("DB_NAME");
    cfg.user = getEnv("DB_USER");
    cfg.password = getEnv("DB_PASSWORD");
    return cfg;
}

std::string DbConfig::connectionString() const {
    return "host=" + quote(host) +
           " port=" + quote(port) +
           " dbname=" + quote(name) +
           " user=" + quote(user) +
           " password=" + quote(password) +
           " connect_timeout=5";
}

}  // namespace sis
