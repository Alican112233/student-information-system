// sis - Student Information System CLI
//
//   sis ping
//   sis add    --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu
//   sis list
//   sis update --id 1001 --email ali.yilmaz@school.edu
//   sis delete --id 1001
//   sis log    [--lines 20]
//
// Input is validated before anything is sent to the database, and every
// command, commit, rollback and error is written to the log file.

#include <algorithm>
#include <deque>
#include <exception>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include <pqxx/pqxx>

#include "cli_args.hpp"
#include "config.hpp"
#include "database.hpp"
#include "errors.hpp"
#include "logger.hpp"
#include "student.hpp"
#include "student_repository.hpp"
#include "validation.hpp"

namespace {

constexpr const char* kVersion = "0.3.0";

// Exit codes (documented in MANUAL.md)
constexpr int kExitOk = 0;
constexpr int kExitError = 1;
constexpr int kExitUsage = 2;
constexpr int kExitNotFound = 3;
constexpr int kExitConnection = 4;
constexpr int kExitSql = 5;
constexpr int kExitValidation = 6;
constexpr int kExitDuplicate = 7;

void printUsage() {
    std::cout <<
        "Student Information System (sis) v" << kVersion << "\n"
        "\n"
        "Usage: sis <command> [options]\n"
        "\n"
        "Commands:\n"
        "  add     --id N --name TEXT --surname TEXT --dept TEXT --email TEXT\n"
        "                         Add a new student\n"
        "  list                   List all students\n"
        "  update  --id N [--name TEXT] [--surname TEXT] [--dept TEXT] [--email TEXT]\n"
        "                         Change one or more fields of a student\n"
        "  delete  --id N         Delete a student\n"
        "  log     [--lines N]    Show the last N lines of the log file (default 20)\n"
        "  ping                   Check the connection to PostgreSQL\n"
        "  --version              Show version\n"
        "  -h, --help             Show this help\n"
        "\n"
        "Connection settings are read from DB_HOST, DB_PORT, DB_NAME, DB_USER, DB_PASSWORD.\n"
        "Log file: SIS_LOG_FILE (default logs/sis.log).\n";
}

// Number of characters shown on screen (UTF-8 aware, so "Şahin" counts as 5).
std::size_t displayWidth(const std::string& text) {
    std::size_t width = 0;
    for (unsigned char c : text) {
        if ((c & 0xC0) != 0x80) {
            ++width;
        }
    }
    return width;
}

std::string pad(const std::string& text, std::size_t width) {
    const std::size_t w = displayWidth(text);
    return text + std::string(w < width ? width - w : 0, ' ');
}

void printStudents(const std::vector<sis::Student>& students) {
    const std::vector<std::string> headers = {"ID", "NAME", "SURNAME", "DEPT", "EMAIL"};
    std::vector<std::vector<std::string>> rows;
    for (const auto& s : students) {
        rows.push_back({std::to_string(s.id), s.name, s.surname, s.department, s.email});
    }

    std::vector<std::size_t> widths;
    for (const auto& h : headers) {
        widths.push_back(h.size());
    }
    for (const auto& row : rows) {
        for (std::size_t i = 0; i < row.size(); ++i) {
            widths[i] = std::max(widths[i], displayWidth(row[i]));
        }
    }

    auto printRow = [&](const std::vector<std::string>& cells) {
        for (std::size_t i = 0; i < cells.size(); ++i) {
            const bool last = (i + 1 == cells.size());
            std::cout << (last ? cells[i] : pad(cells[i], widths[i]) + "  ");
        }
        std::cout << "\n";
    };
    printRow(headers);
    std::vector<std::string> line;
    for (std::size_t w : widths) {
        line.push_back(std::string(w, '-'));
    }
    printRow(line);
    for (const auto& row : rows) {
        printRow(row);
    }
}

void printStudent(const sis::Student& s) {
    std::cout << "  ID:         " << s.id << "\n"
              << "  Name:       " << s.name << " " << s.surname << "\n"
              << "  Department: " << s.department << "\n"
              << "  E-mail:     " << s.email << "\n";
}

// Opens the connection and makes sure the table exists.
struct Session {
    sis::Database db;
    sis::StudentRepository repo;

    Session() : db(sis::DbConfig::fromEnvironment()), repo(db.connection()) {
        repo.ensureSchema();
    }
};

int cmdPing() {
    const auto config = sis::DbConfig::fromEnvironment();
    sis::Database db(config);
    std::cout << "Connected to " << config.host << ":" << config.port
              << "/" << config.name << "\n"
              << db.ping() << "\n";
    return kExitOk;
}

int cmdAdd(const std::vector<std::string>& args) {
    const auto opts = sis::parseOptions(args, {"id", "name", "surname", "dept", "email"});
    sis::Student s;
    s.id = sis::parseId(sis::requireOption(opts, "id"));
    s.name = sis::requireOption(opts, "name");
    s.surname = sis::requireOption(opts, "surname");
    s.department = sis::requireOption(opts, "dept");
    s.email = sis::requireOption(opts, "email");
    s = sis::validateStudent(s);  // throws ValidationError before touching the DB

    Session session;
    session.repo.add(s);
    sis::logger::info("add: student " + std::to_string(s.id) + " (" + s.email + ") added");
    std::cout << "Student added:\n";
    printStudent(s);
    return kExitOk;
}

int cmdList(const std::vector<std::string>& args) {
    sis::parseOptions(args, {});  // list takes no options
    Session session;
    const auto students = session.repo.list();
    sis::logger::info("list: " + std::to_string(students.size()) + " student(s) listed");
    if (students.empty()) {
        std::cout << "No students found.\n";
        return kExitOk;
    }
    printStudents(students);
    std::cout << "\n" << students.size() << " student(s)\n";
    return kExitOk;
}

int cmdUpdate(const std::vector<std::string>& args) {
    const auto opts = sis::parseOptions(args, {"id", "name", "surname", "dept", "email"});
    const int id = sis::validateId(sis::parseId(sis::requireOption(opts, "id")));

    sis::StudentUpdate changes;
    if (opts.count("name")) changes.name = opts.at("name");
    if (opts.count("surname")) changes.surname = opts.at("surname");
    if (opts.count("dept")) changes.department = opts.at("dept");
    if (opts.count("email")) changes.email = opts.at("email");
    if (changes.empty()) {
        throw sis::UsageError("Nothing to update. Give at least one of --name, --surname, --dept, --email");
    }
    changes = sis::validateUpdate(changes);

    Session session;
    const sis::Student updated = session.repo.update(id, changes);
    sis::logger::info("update: student " + std::to_string(id) + " updated");
    std::cout << "Student updated:\n";
    printStudent(updated);
    return kExitOk;
}

int cmdDelete(const std::vector<std::string>& args) {
    const auto opts = sis::parseOptions(args, {"id"});
    const int id = sis::validateId(sis::parseId(sis::requireOption(opts, "id")));

    Session session;
    const sis::Student deleted = session.repo.remove(id);
    sis::logger::info("delete: student " + std::to_string(id) + " deleted");
    std::cout << "Student deleted: " << deleted.id << " " << deleted.name << " "
              << deleted.surname << "\n";
    return kExitOk;
}

int cmdLog(const std::vector<std::string>& args) {
    const auto opts = sis::parseOptions(args, {"lines"});
    const int lines = opts.count("lines") ? sis::parseId(opts.at("lines")) : 20;

    std::ifstream in(sis::logger::file());
    if (!in) {
        std::cout << "No log file yet (" << sis::logger::file() << ").\n";
        return kExitOk;
    }
    std::deque<std::string> last;
    for (std::string line; std::getline(in, line);) {
        last.push_back(line);
        if (static_cast<int>(last.size()) > lines) {
            last.pop_front();
        }
    }
    for (const auto& line : last) {
        std::cout << line << "\n";
    }
    return kExitOk;
}

// Command line as one string, for the log ("add --id 1001 ...").
std::string joinArgs(int argc, char* argv[]) {
    std::string text;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        text += (i > 1 ? " " : "") + (arg.find(' ') != std::string::npos ? "\"" + arg + "\"" : arg);
    }
    return text;
}

// Prints the message for the user and writes it to the log.
int fail(int code, const std::string& message, bool showHelpHint = false) {
    std::cerr << "Error: " << message << "\n";
    if (showHelpHint) {
        std::cerr << "Run 'sis --help' for usage.\n";
    }
    sis::logger::error(message + " (exit " + std::to_string(code) + ")");
    return code;
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc < 2) {
        printUsage();
        return kExitUsage;
    }

    const std::string command = argv[1];
    const std::vector<std::string> args(argv + 2, argv + argc);

    try {
        if (command == "-h" || command == "--help" || command == "help") {
            printUsage();
            return kExitOk;
        }
        if (command == "--version") {
            std::cout << "sis " << kVersion << "\n";
            return kExitOk;
        }
        if (command == "log") return cmdLog(args);

        sis::logger::info("command: sis " + joinArgs(argc, argv));
        if (command == "ping") return cmdPing();
        if (command == "add") return cmdAdd(args);
        if (command == "list") return cmdList(args);
        if (command == "update") return cmdUpdate(args);
        if (command == "delete") return cmdDelete(args);

        return fail(kExitUsage, "Unknown command '" + command + "'", true);
    } catch (const sis::UsageError& e) {
        return fail(kExitUsage, e.what(), true);
    } catch (const sis::ValidationError& e) {
        return fail(kExitValidation, e.what());
    } catch (const sis::NotFoundError& e) {
        return fail(kExitNotFound, e.what());
    } catch (const sis::DuplicateError& e) {
        return fail(kExitDuplicate, e.what());
    } catch (const pqxx::broken_connection& e) {
        return fail(kExitConnection, std::string("cannot connect to the database: ") + e.what());
    } catch (const pqxx::sql_error& e) {
        return fail(kExitSql, std::string("database error: ") + e.what());
    } catch (const std::exception& e) {
        return fail(kExitError, e.what());
    }
}
