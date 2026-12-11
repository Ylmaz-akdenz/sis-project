#include "sis/options.hpp"

namespace sis {

namespace {

bool is_allowed(const std::string& key, const std::vector<std::string>& allowed) {
    for (const std::string& a : allowed) {
        if (a == key) {
            return true;
        }
    }
    return false;
}

}  // namespace

std::string parse_options(int argc, char* argv[], int start,
                          const std::vector<std::string>& allowed,
                          std::map<std::string, std::string>& out) {
    // options always come in pairs: --key value
    for (int i = start; i < argc; i += 2) {
        std::string arg = argv[i];

        if (arg.size() < 3 || arg.substr(0, 2) != "--") {
            return "expected an option like --id, got '" + arg + "'";
        }

        std::string key = arg.substr(2);
        if (!is_allowed(key, allowed)) {
            return "unknown option --" + key;
        }

        // the value must exist and must not be the next option
        if (i + 1 >= argc || std::string(argv[i + 1]).substr(0, 2) == "--") {
            return "missing value for --" + key;
        }

        if (out.count(key) > 0) {
            return "option --" + key + " is given twice";
        }
        out[key] = argv[i + 1];
    }
    return "";
}

}  // namespace sis
