#pragma once

#include <optional>
#include <vector>

#include <pqxx/pqxx>

#include "student.hpp"

namespace sis {

// All SQL for the "students" table lives here.
//
// Every write operation runs inside its own transaction (pqxx::work):
//   - all checks and the change itself happen in the same transaction,
//   - tx.commit() is called only when everything succeeded,
//   - if anything throws before commit, the transaction is rolled back,
//     so the table is never left half-changed.
// Every commit and rollback is written to the log file (see logger.hpp).
class StudentRepository {
public:
    explicit StudentRepository(pqxx::connection& conn);

    // Creates the table if it does not exist yet (safe to call every time).
    void ensureSchema();

    // Inserts a new student. Throws DuplicateError if the ID or e-mail is taken.
    void add(const Student& student);

    // Returns all students ordered by ID.
    std::vector<Student> list();

    // Returns the student with the given ID, or std::nullopt.
    std::optional<Student> findById(int id);

    // Changes only the fields that are set in `changes` and returns the
    // updated row. Throws NotFoundError or DuplicateError (e-mail taken).
    Student update(int id, const StudentUpdate& changes);

    // Deletes a student and returns the deleted row. Throws NotFoundError.
    Student remove(int id);

    // Number of students in the table.
    long count();

private:
    pqxx::connection& conn_;
};

}  // namespace sis
