#pragma once

#include <string>

namespace sis {

// Each call adds one line to the log file, for example:
//   2026-12-12 01:02:03 [INFO] Added student 1001 (Ali Yilmaz)
// The file is SIS_LOG_FILE, or /var/log/sis/sis.log if that is not set.
// If the file cannot be opened the line is skipped, so logging never stops a command.
void log_info(const std::string& message);
void log_error(const std::string& message);

}  // namespace sis
