#include "database.hpp"

namespace sis {

Database::Database(const DbConfig& config)
    : conn_(std::make_unique<pqxx::connection>(config.connectionString())) {}

std::string Database::ping() {
    pqxx::read_transaction tx(*conn_);
    return tx.query_value<std::string>("SELECT version()");
}

}  // namespace sis
