#pragma once

#include <stdexcept>

namespace sis {

// Base class for errors that have a clear, user-facing message.
// main() maps each type to its own exit code.
class SisError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

// Wrong command line usage (unknown option, missing value, ...).
class UsageError : public SisError {
public:
    using SisError::SisError;
};

// Input is syntactically fine but not acceptable (bad e-mail, empty name, ...).
class ValidationError : public SisError {
public:
    using SisError::SisError;
};

// The requested student does not exist.
class NotFoundError : public SisError {
public:
    using SisError::SisError;
};

// The ID or e-mail is already used by another student.
class DuplicateError : public SisError {
public:
    using SisError::SisError;
};

}  // namespace sis
