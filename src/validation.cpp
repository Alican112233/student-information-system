#include "validation.hpp"

#include <algorithm>
#include <cctype>
#include <regex>

#include "errors.hpp"

namespace sis {

namespace {

constexpr int kMaxId = 99999999;
constexpr std::size_t kMaxNameChars = 50;
constexpr std::size_t kMaxEmailChars = 100;

std::string trim(const std::string& text) {
    const auto first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return "";
    }
    const auto last = text.find_last_not_of(" \t\r\n");
    return text.substr(first, last - first + 1);
}

// Counts characters, not bytes, so "Şahin" is 5 characters long.
std::size_t utf8Length(const std::string& text) {
    return static_cast<std::size_t>(std::count_if(text.begin(), text.end(), [](char c) {
        return (static_cast<unsigned char>(c) & 0xC0) != 0x80;
    }));
}

}  // namespace

int validateId(int id) {
    if (id < 1 || id > kMaxId) {
        throw ValidationError("Student ID must be between 1 and " + std::to_string(kMaxId));
    }
    return id;
}

std::string validateName(const std::string& value, const std::string& field) {
    const std::string name = trim(value);
    if (name.empty()) {
        throw ValidationError("The " + field + " must not be empty");
    }
    if (utf8Length(name) > kMaxNameChars) {
        throw ValidationError("The " + field + " must be at most " + std::to_string(kMaxNameChars) +
                              " characters");
    }
    for (char c : name) {
        const auto u = static_cast<unsigned char>(c);
        // Bytes >= 0x80 belong to multi-byte UTF-8 letters such as ç, ğ, ı, ö, ş, ü.
        const bool ok = std::isalpha(u) || u >= 0x80 || c == ' ' || c == '-' || c == '\'';
        if (!ok) {
            throw ValidationError("The " + field + " '" + name +
                                  "' may contain only letters, spaces, ' and -");
        }
    }
    return name;
}

std::string validateDepartment(const std::string& value) {
    std::string dept = trim(value);
    if (dept.size() < 2 || dept.size() > 10) {
        throw ValidationError("Department must be 2-10 characters (e.g. CSE)");
    }
    for (char& c : dept) {
        const auto u = static_cast<unsigned char>(c);
        if (!std::isalnum(u)) {
            throw ValidationError("Department '" + dept + "' may contain only letters A-Z and digits");
        }
        c = static_cast<char>(std::toupper(u));
    }
    return dept;
}

std::string validateEmail(const std::string& value) {
    std::string email = trim(value);
    std::transform(email.begin(), email.end(), email.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

    static const std::regex pattern(R"(^[a-z0-9._%+-]+@[a-z0-9-]+(\.[a-z0-9-]+)*\.[a-z]{2,}$)");
    if (email.size() > kMaxEmailChars || !std::regex_match(email, pattern) ||
        email.find("..") != std::string::npos || email.front() == '.') {
        throw ValidationError("Invalid e-mail address '" + trim(value) + "' (expected e.g. ali@school.edu)");
    }
    return email;
}

Student validateStudent(const Student& student) {
    Student clean;
    clean.id = validateId(student.id);
    clean.name = validateName(student.name, "name");
    clean.surname = validateName(student.surname, "surname");
    clean.department = validateDepartment(student.department);
    clean.email = validateEmail(student.email);
    return clean;
}

StudentUpdate validateUpdate(const StudentUpdate& changes) {
    StudentUpdate clean;
    if (changes.name) clean.name = validateName(*changes.name, "name");
    if (changes.surname) clean.surname = validateName(*changes.surname, "surname");
    if (changes.department) clean.department = validateDepartment(*changes.department);
    if (changes.email) clean.email = validateEmail(*changes.email);
    return clean;
}

}  // namespace sis
