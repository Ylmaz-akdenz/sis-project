#pragma once

namespace sis {

// Exit codes of the sis command, so scripts and tests can tell errors apart.
constexpr int kExitOk = 0;            // the command worked
constexpr int kExitUsage = 1;         // wrong command or options
constexpr int kExitInvalidInput = 2;  // bad value, duplicate or missing student
constexpr int kExitDatabase = 3;      // database cannot be reached or a query failed

}  // namespace sis
