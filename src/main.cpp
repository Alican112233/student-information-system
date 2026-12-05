// sis - Student Information System CLI
//
// Week 2 scope: database connectivity check (sis ping) so the Docker
// network / container setup can be verified end to end.
// CRUD commands (add, list, update, delete) are implemented in week 3.

#include <exception>
#include <iostream>
#include <string>

#include <pqxx/pqxx>

#include "config.hpp"
#include "database.hpp"

namespace {

constexpr const char* kVersion = "0.2.0";

void printUsage() {
    std::cout <<
        "Student Information System (sis) v" << kVersion << "\n"
        "\n"
        "Usage: sis <command> [options]\n"
        "\n"
        "Commands:\n"
        "  ping              Check the connection to PostgreSQL\n"
        "  add               Add a student            (coming in v1.0)\n"
        "  list              List students            (coming in v1.0)\n"
        "  update            Update a student         (coming in v1.0)\n"
        "  delete            Delete a student         (coming in v1.0)\n"
        "  --version         Show version\n"
        "  -h, --help        Show this help\n"
        "\n"
        "Connection settings are read from DB_HOST, DB_PORT, DB_NAME, DB_USER, DB_PASSWORD.\n";
}

int cmdPing() {
    const auto config = sis::DbConfig::fromEnvironment();
    sis::Database db(config);
    std::cout << "Connected to " << config.host << ":" << config.port
              << "/" << config.name << "\n"
              << db.ping() << "\n";
    return 0;
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc < 2) {
        printUsage();
        return 1;
    }

    const std::string command = argv[1];

    try {
        if (command == "-h" || command == "--help" || command == "help") {
            printUsage();
            return 0;
        }
        if (command == "--version") {
            std::cout << "sis " << kVersion << "\n";
            return 0;
        }
        if (command == "ping") {
            return cmdPing();
        }
        if (command == "add" || command == "list" || command == "update" || command == "delete") {
            std::cerr << "Command '" << command << "' is not implemented yet (planned for v1.0).\n";
            return 3;
        }

        std::cerr << "Unknown command: " << command << "\n\n";
        printUsage();
        return 2;
    } catch (const pqxx::broken_connection& e) {
        std::cerr << "Error: cannot connect to the database: " << e.what() << "\n";
        return 4;
    } catch (const pqxx::sql_error& e) {
        std::cerr << "Error: SQL error: " << e.what() << "\n";
        return 5;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
}
