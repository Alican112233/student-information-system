// Integration tests: StudentRepository against a real PostgreSQL database.
//
// Connection settings come from DB_HOST, DB_PORT, DB_NAME, DB_USER, DB_PASSWORD
// (the same variables the application uses). If DB_NAME is not set the tests
// are skipped, so the unit tests can still run on a machine without a database.
//
// The tests only touch IDs 990001-990099 and clean them up before and after.

#include <cstdlib>
#include <memory>

#include <gtest/gtest.h>

#include "config.hpp"
#include "database.hpp"
#include "errors.hpp"
#include "logger.hpp"
#include "student_repository.hpp"

using namespace sis;

namespace {

Student makeStudent(int id, const std::string& email) {
    return Student{id, "Test", "Student", "CSE", email};
}

}  // namespace

class RepositoryTest : public ::testing::Test {
protected:
    void SetUp() override {
        if (std::getenv("DB_NAME") == nullptr) {
            GTEST_SKIP() << "DB_NAME not set - integration tests need PostgreSQL";
        }
        logger::setFile("test-logs/sis-test.log");
        db_ = std::make_unique<Database>(DbConfig::fromEnvironment());
        repo_ = std::make_unique<StudentRepository>(db_->connection());
        repo_->ensureSchema();
        cleanUp();
    }

    void TearDown() override {
        if (db_) {
            cleanUp();
        }
    }

    void cleanUp() {
        pqxx::work tx(db_->connection());
        tx.exec("DELETE FROM students WHERE id BETWEEN 990001 AND 990099");
        tx.commit();
    }

    long testRows() {
        pqxx::read_transaction tx(db_->connection());
        return tx.query_value<long>("SELECT count(*) FROM students WHERE id BETWEEN 990001 AND 990099");
    }

    std::unique_ptr<Database> db_;
    std::unique_ptr<StudentRepository> repo_;
};

TEST_F(RepositoryTest, AddThenFindReturnsSameData) {
    repo_->add(Student{990001, "Ayşe", "Şahin", "EEE", "ayse.test@school.edu"});

    const auto found = repo_->findById(990001);
    ASSERT_TRUE(found.has_value());
    EXPECT_EQ(found->name, "Ayşe");
    EXPECT_EQ(found->surname, "Şahin");
    EXPECT_EQ(found->department, "EEE");
    EXPECT_EQ(found->email, "ayse.test@school.edu");
    EXPECT_FALSE(repo_->findById(990099).has_value());
}

TEST_F(RepositoryTest, ListIsOrderedById) {
    repo_->add(makeStudent(990003, "c.test@school.edu"));
    repo_->add(makeStudent(990001, "a.test@school.edu"));
    repo_->add(makeStudent(990002, "b.test@school.edu"));

    std::vector<int> ids;
    for (const auto& s : repo_->list()) {
        if (s.id >= 990001 && s.id <= 990099) ids.push_back(s.id);
    }
    EXPECT_EQ(ids, (std::vector<int>{990001, 990002, 990003}));
}

TEST_F(RepositoryTest, DuplicateIdIsRejectedAndNothingIsWritten) {
    repo_->add(makeStudent(990001, "first.test@school.edu"));
    EXPECT_THROW(repo_->add(makeStudent(990001, "second.test@school.edu")), DuplicateError);
    EXPECT_EQ(testRows(), 1);
    EXPECT_EQ(repo_->findById(990001)->email, "first.test@school.edu");
}

TEST_F(RepositoryTest, DuplicateEmailIsRejected) {
    repo_->add(makeStudent(990001, "same.test@school.edu"));
    EXPECT_THROW(repo_->add(makeStudent(990002, "SAME.test@school.edu")), DuplicateError);
    EXPECT_FALSE(repo_->findById(990002).has_value());
}

TEST_F(RepositoryTest, UpdateChangesOnlyGivenFields) {
    repo_->add(Student{990001, "Ali", "Yılmaz", "CSE", "ali.test@school.edu"});

    StudentUpdate changes;
    changes.email = "ali.new.test@school.edu";
    const Student updated = repo_->update(990001, changes);

    EXPECT_EQ(updated.email, "ali.new.test@school.edu");
    EXPECT_EQ(updated.name, "Ali");
    EXPECT_EQ(updated.surname, "Yılmaz");
    EXPECT_EQ(updated.department, "CSE");
    EXPECT_EQ(repo_->findById(990001)->email, "ali.new.test@school.edu");
}

TEST_F(RepositoryTest, UpdateOfMissingStudentThrowsNotFound) {
    StudentUpdate changes;
    changes.name = "Nobody";
    EXPECT_THROW(repo_->update(990099, changes), NotFoundError);
}

TEST_F(RepositoryTest, FailedUpdateIsRolledBack) {
    repo_->add(Student{990001, "Ali", "Yılmaz", "CSE", "ali.test@school.edu"});
    repo_->add(Student{990002, "Veli", "Kaya", "EEE", "veli.test@school.edu"});

    // Name change is valid, but the e-mail belongs to 990002, so the whole
    // transaction must be rolled back: the name must NOT change either.
    StudentUpdate changes;
    changes.name = "Changed";
    changes.email = "veli.test@school.edu";
    EXPECT_THROW(repo_->update(990001, changes), DuplicateError);

    const auto after = repo_->findById(990001);
    ASSERT_TRUE(after.has_value());
    EXPECT_EQ(after->name, "Ali");
    EXPECT_EQ(after->email, "ali.test@school.edu");
}

TEST_F(RepositoryTest, DeleteRemovesStudent) {
    repo_->add(makeStudent(990001, "del.test@school.edu"));
    const Student deleted = repo_->remove(990001);
    EXPECT_EQ(deleted.id, 990001);
    EXPECT_FALSE(repo_->findById(990001).has_value());
    EXPECT_THROW(repo_->remove(990001), NotFoundError);
}
