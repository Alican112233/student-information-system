#include "cli_args.hpp"

#include <cctype>
#include <limits>

#include "errors.hpp"

namespace sis {

Options parseOptions(const std::vector<std::string>& args, const std::set<std::string>& allowed) {
    Options options;
    for (std::size_t i = 0; i < args.size(); ++i) {
        const std::string& arg = args[i];
        if (arg.rfind("--", 0) != 0 || arg.size() == 2) {
            throw UsageError("Unexpected argument '" + arg + "'. Options must look like --name value");
        }
        const std::string key = arg.substr(2);
        if (allowed.count(key) == 0) {
            throw UsageError("Unknown option '--" + key + "'");
        }
        if (options.count(key) != 0) {
            throw UsageError("Option '--" + key + "' is given more than once");
        }
        if (i + 1 >= args.size() || args[i + 1].rfind("--", 0) == 0) {
            throw UsageError("Option '--" + key + "' needs a value");
        }
        options[key] = args[++i];
    }
    return options;
}

std::string requireOption(const Options& options, const std::string& key) {
    const auto it = options.find(key);
    if (it == options.end()) {
        throw UsageError("Missing required option --" + key);
    }
    return it->second;
}

int parseId(const std::string& text) {
    if (text.empty() || text.size() > 10) {
        throw UsageError("Invalid student ID '" + text + "': expected a positive number");
    }
    long long value = 0;
    for (char c : text) {
        if (!std::isdigit(static_cast<unsigned char>(c))) {
            throw UsageError("Invalid student ID '" + text + "': expected a positive number");
        }
        value = value * 10 + (c - '0');
    }
    if (value > std::numeric_limits<int>::max()) {
        throw UsageError("Invalid student ID '" + text + "': number is too large");
    }
    return static_cast<int>(value);
}

}  // namespace sis
