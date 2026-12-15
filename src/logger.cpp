#include "sis/logger.hpp"

#include <cstdlib>
#include <ctime>
#include <fstream>

namespace sis {

namespace {

std::string log_path() {
    const char* path = std::getenv("SIS_LOG_FILE");
    if (path == nullptr || std::string(path).empty()) {
        return "/var/log/sis/sis.log";
    }
    return path;
}

void write_line(const std::string& level, const std::string& message) {
    // append mode: old lines are kept, the new line goes to the end
    std::ofstream file(log_path(), std::ios::app);
    if (!file) {
        return;
    }

    std::time_t now = std::time(nullptr);
    char stamp[32];
    std::strftime(stamp, sizeof(stamp), "%Y-%m-%d %H:%M:%S", std::localtime(&now));

    file << stamp << " [" << level << "] " << message << "\n";
}

}  // namespace

void log_info(const std::string& message) {
    write_line("INFO", message);
}

void log_error(const std::string& message) {
    write_line("ERROR", message);
}

}  // namespace sis
