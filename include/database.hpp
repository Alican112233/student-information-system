#pragma once

#include <memory>
#include <string>

#include <pqxx/pqxx>

#include "config.hpp"

namespace sis {

// Thin wrapper around a libpqxx connection.
// Week 2: connection + health check. CRUD and transactions are added in week 3.
class Database {
public:
    explicit Database(const DbConfig& config);

    // Runs a trivial query and returns the PostgreSQL server version string.
    std::string ping();

    pqxx::connection& connection() { return *conn_; }

private:
    std::unique_ptr<pqxx::connection> conn_;
};

}  // namespace sis
