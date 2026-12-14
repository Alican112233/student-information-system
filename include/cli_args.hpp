#pragma once

#include <map>
#include <set>
#include <string>
#include <vector>

namespace sis {

// Options given as "--key value" pairs, e.g. {"id" -> "1001", "name" -> "Ali"}.
using Options = std::map<std::string, std::string>;

// Parses "--key value" pairs. Only keys in `allowed` are accepted.
// Throws UsageError for unknown options, missing values, repeated options
// or stray arguments.
Options parseOptions(const std::vector<std::string>& args, const std::set<std::string>& allowed);

// Returns the value of a required option or throws UsageError.
std::string requireOption(const Options& options, const std::string& key);

// Converts a student ID given on the command line to an int.
// Accepts only digits (no sign, no spaces, no trailing text).
// Throws UsageError if the text is not a valid number.
int parseId(const std::string& text);

}  // namespace sis
