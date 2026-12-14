#include "student_repository.hpp"

#include <string>

#include "errors.hpp"
#include "logger.hpp"

namespace sis {

namespace {

// Runs `body` inside one transaction:
//   - body returns normally  -> COMMIT, logged as INFO
//   - body throws            -> ROLLBACK, logged as WARN, exception re-thrown
// Nothing is written to the table unless the whole body succeeded.
template <typename Body>
auto inTransaction(pqxx::connection& conn, const std::string& name, Body body) {
    pqxx::work tx(conn, name);
    try {
        auto result = body(tx);
        tx.commit();
        logger::info(name + ": committed");
        return result;
    } catch (const std::exception& e) {
        try {
            tx.abort();  // explicit ROLLBACK
        } catch (...) {
            // the connection may already be broken; the server rolls back anyway
        }
        logger::warn(name + ": rolled back (" + e.what() + ")");
        throw;
    }
}

constexpr const char* kSelectColumns = "id, name, surname, department, email";

Student rowToStudent(const pqxx::row& row) {
    Student s;
    s.id = row["id"].as<int>();
    s.name = row["name"].as<std::string>();
    s.surname = row["surname"].as<std::string>();
    s.department = row["department"].as<std::string>();
    s.email = row["email"].as<std::string>();
    return s;
}

bool idExists(pqxx::work& tx, int id) {
    return !tx.exec_params("SELECT 1 FROM students WHERE id = $1", id).empty();
}

// True if another student (not `exceptId`) already uses this e-mail.
bool emailTaken(pqxx::work& tx, const std::string& email, int exceptId) {
    return !tx.exec_params(
                  "SELECT 1 FROM students WHERE lower(email) = lower($1) AND id <> $2",
                  email, exceptId)
                .empty();
}

}  // namespace

StudentRepository::StudentRepository(pqxx::connection& conn) : conn_(conn) {}

void StudentRepository::ensureSchema() {
    pqxx::work tx(conn_, "ensure_schema");
    tx.exec(
        "CREATE TABLE IF NOT EXISTS students ("
        "  id          INTEGER      PRIMARY KEY CHECK (id > 0),"
        "  name        VARCHAR(50)  NOT NULL,"
        "  surname     VARCHAR(50)  NOT NULL,"
        "  department  VARCHAR(10)  NOT NULL,"
        "  email       VARCHAR(100) NOT NULL UNIQUE,"
        "  created_at  TIMESTAMPTZ  NOT NULL DEFAULT now(),"
        "  updated_at  TIMESTAMPTZ  NOT NULL DEFAULT now()"
        ")");
    tx.commit();
}

void StudentRepository::add(const Student& s) {
    inTransaction(conn_, "add_student " + std::to_string(s.id), [&](pqxx::work& tx) {
        if (idExists(tx, s.id)) {
            throw DuplicateError("A student with ID " + std::to_string(s.id) + " already exists");
        }
        if (emailTaken(tx, s.email, s.id)) {
            throw DuplicateError("E-mail " + s.email + " is already used by another student");
        }

        try {
            tx.exec_params(
                "INSERT INTO students (id, name, surname, department, email) "
                "VALUES ($1, $2, $3, $4, $5)",
                s.id, s.name, s.surname, s.department, s.email);
        } catch (const pqxx::unique_violation&) {
            // Another client inserted the same ID/e-mail between our check and
            // the INSERT. The constraint protects us; report it the same way.
            throw DuplicateError("A student with this ID or e-mail already exists");
        }
        return true;
    });
}

std::vector<Student> StudentRepository::list() {
    pqxx::read_transaction tx(conn_, "list_students");
    const pqxx::result rows =
        tx.exec(std::string("SELECT ") + kSelectColumns + " FROM students ORDER BY id");

    std::vector<Student> students;
    students.reserve(rows.size());
    for (const auto& row : rows) {
        students.push_back(rowToStudent(row));
    }
    return students;
}

std::optional<Student> StudentRepository::findById(int id) {
    pqxx::read_transaction tx(conn_, "find_student");
    const pqxx::result rows = tx.exec_params(
        std::string("SELECT ") + kSelectColumns + " FROM students WHERE id = $1", id);
    if (rows.empty()) {
        return std::nullopt;
    }
    return rowToStudent(rows[0]);
}

Student StudentRepository::update(int id, const StudentUpdate& changes) {
    return inTransaction(conn_, "update_student " + std::to_string(id), [&](pqxx::work& tx) {
        // Lock the row so nobody else can change or delete it until we commit.
        if (tx.exec_params("SELECT 1 FROM students WHERE id = $1 FOR UPDATE", id).empty()) {
            throw NotFoundError("No student with ID " + std::to_string(id));
        }
        if (changes.email && emailTaken(tx, *changes.email, id)) {
            throw DuplicateError("E-mail " + *changes.email + " is already used by another student");
        }

        // COALESCE keeps the old value when the parameter is NULL (field not given).
        const pqxx::result rows = tx.exec_params(
            std::string("UPDATE students SET "
                        "  name       = COALESCE($2, name),"
                        "  surname    = COALESCE($3, surname),"
                        "  department = COALESCE($4, department),"
                        "  email      = COALESCE($5, email),"
                        "  updated_at = now() "
                        "WHERE id = $1 RETURNING ") + kSelectColumns,
            id, changes.name, changes.surname, changes.department, changes.email);
        return rowToStudent(rows[0]);
    });
}

Student StudentRepository::remove(int id) {
    return inTransaction(conn_, "delete_student " + std::to_string(id), [&](pqxx::work& tx) {
        const pqxx::result rows = tx.exec_params(
            std::string("DELETE FROM students WHERE id = $1 RETURNING ") + kSelectColumns, id);
        if (rows.empty()) {
            throw NotFoundError("No student with ID " + std::to_string(id));
        }
        return rowToStudent(rows[0]);
    });
}

long StudentRepository::count() {
    pqxx::read_transaction tx(conn_, "count_students");
    return tx.query_value<long>("SELECT count(*) FROM students");
}

}  // namespace sis
