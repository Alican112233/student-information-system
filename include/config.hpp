#pragma once

#include <string>

namespace sis {

// Database connection settings, read from environment variables
// (set by scripts/start.sh when the container is started).
struct DbConfig {
    std::string host;
    std::string port;
    std::string name;
    std::string user;
    std::string password;

    // Reads DB_HOST, DB_PORT, DB_NAME, DB_USER, DB_PASSWORD.
    // Throws std::runtime_error if a required variable is missing.
    static DbConfig fromEnvironment();

    // libpq connection string, e.g. "host=sis-db port=5432 dbname=..."
    std::string connectionString() const;
};

}  // namespace sis
