#pragma once

#include <string>

#include "student.hpp"

namespace sis {

// Input validation. Each function returns the cleaned value (trimmed,
// normalised) or throws ValidationError with a message for the user.
//
// Rules:
//   id          1 .. 99999999
//   name        1-50 characters, letters (also Turkish letters), space, ' and -
//   surname     same as name
//   department  2-10 characters, letters and digits, stored in UPPERCASE (e.g. CSE)
//   email       local@domain.tld, max 100 characters, stored in lowercase

int validateId(int id);
std::string validateName(const std::string& value, const std::string& field = "name");
std::string validateDepartment(const std::string& value);
std::string validateEmail(const std::string& value);

// Validates and normalises every field of a new student.
Student validateStudent(const Student& student);

// Validates and normalises only the fields that are set.
StudentUpdate validateUpdate(const StudentUpdate& changes);

}  // namespace sis
