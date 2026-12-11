#pragma once

#include <map>
#include <string>
#include <vector>

namespace sis {

// Reads "--key value" pairs from argv, starting at argv[start].
// Only keys in "allowed" are accepted. Results go into "out" without the "--".
// Returns an empty string on success, otherwise a short error message.
std::string parse_options(int argc, char* argv[], int start,
                          const std::vector<std::string>& allowed,
                          std::map<std::string, std::string>& out);

}  // namespace sis
