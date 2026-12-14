// Unit tests: input validation and command line parsing.
// They do not need a database.

#include <gtest/gtest.h>

#include "cli_args.hpp"
#include "errors.hpp"
#include "validation.hpp"

using namespace sis;

TEST(Validation, ValidStudentIsNormalised) {
    Student in{1001, "  Ali ", "Yılmaz", "cse", " Ali@School.EDU "};
    const Student out = validateStudent(in);
    EXPECT_EQ(out.id, 1001);
    EXPECT_EQ(out.name, "Ali");
    EXPECT_EQ(out.surname, "Yılmaz");
    EXPECT_EQ(out.department, "CSE");
    EXPECT_EQ(out.email, "ali@school.edu");
}

TEST(Validation, InvalidEmailsAreRejected) {
    for (const char* bad : {"", "ali", "ali@", "@school.edu", "ali@school", "ali@@school.edu",
                            "ali school@school.edu", "ali..veli@school.edu", ".ali@school.edu"}) {
        EXPECT_THROW(validateEmail(bad), ValidationError) << "accepted: " << bad;
    }
    EXPECT_EQ(validateEmail("ali.yilmaz+cs@mail.school.edu.tr"), "ali.yilmaz+cs@mail.school.edu.tr");
}

TEST(Validation, NamesAllowLettersIncludingTurkish) {
    EXPECT_EQ(validateName("Şükrü Çağrı"), "Şükrü Çağrı");
    EXPECT_EQ(validateName("O'Neil-Smith"), "O'Neil-Smith");
    EXPECT_THROW(validateName("Ali3"), ValidationError);
    EXPECT_THROW(validateName("   "), ValidationError);
    EXPECT_THROW(validateName(std::string(51, 'a')), ValidationError);
}

TEST(Validation, DepartmentRules) {
    EXPECT_EQ(validateDepartment("ce2"), "CE2");
    EXPECT_THROW(validateDepartment("C"), ValidationError);
    EXPECT_THROW(validateDepartment("COMPUTERENG1"), ValidationError);
    EXPECT_THROW(validateDepartment("C-S"), ValidationError);
}

TEST(Validation, IdRange) {
    EXPECT_EQ(validateId(1), 1);
    EXPECT_EQ(validateId(99999999), 99999999);
    EXPECT_THROW(validateId(0), ValidationError);
    EXPECT_THROW(validateId(100000000), ValidationError);
}

TEST(Validation, UpdateValidatesOnlyGivenFields) {
    StudentUpdate in;
    in.email = "NEW@School.edu";
    const StudentUpdate out = validateUpdate(in);
    EXPECT_FALSE(out.name.has_value());
    EXPECT_EQ(out.email.value(), "new@school.edu");

    in.department = "x";
    EXPECT_THROW(validateUpdate(in), ValidationError);
}

TEST(CliArgs, ParsesKeyValuePairs) {
    const Options o = parseOptions({"--id", "1001", "--name", "Ali Veli"}, {"id", "name", "email"});
    EXPECT_EQ(o.size(), 2u);
    EXPECT_EQ(o.at("id"), "1001");
    EXPECT_EQ(o.at("name"), "Ali Veli");
    EXPECT_EQ(requireOption(o, "id"), "1001");
    EXPECT_THROW(requireOption(o, "email"), UsageError);
}

TEST(CliArgs, RejectsBadOptions) {
    EXPECT_THROW(parseOptions({"--foo", "1"}, {"id"}), UsageError);           // unknown
    EXPECT_THROW(parseOptions({"--id"}, {"id"}), UsageError);                 // no value
    EXPECT_THROW(parseOptions({"--id", "--name"}, {"id", "name"}), UsageError);
    EXPECT_THROW(parseOptions({"--id", "1", "--id", "2"}, {"id"}), UsageError);  // repeated
    EXPECT_THROW(parseOptions({"1001"}, {"id"}), UsageError);                 // positional
}

TEST(CliArgs, ParseIdAcceptsOnlyDigits) {
    EXPECT_EQ(parseId("1001"), 1001);
    for (const char* bad : {"", "-5", "12abc", " 12", "1.5", "99999999999"}) {
        EXPECT_THROW(parseId(bad), UsageError) << "accepted: " << bad;
    }
}
