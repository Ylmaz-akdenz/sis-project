#include "sis/db.hpp"

#include <cstdlib>
#include <stdexcept>

namespace sis {

namespace {

std::string read_env(const char* name) {
    const char* value = std::getenv(name);
    if (value == nullptr || std::string(value).empty()) {
        throw std::runtime_error(std::string("environment variable ") + name + " is not set");
    }
    return value;
}

}  // namespace

DbConfig load_db_config() {
    DbConfig config;
    config.host = read_env("DB_HOST");
    config.port = read_env("DB_PORT");
    config.name = read_env("DB_NAME");
    config.user = read_env("DB_USER");
    config.password = read_env("DB_PASSWORD");
    return config;
}

pqxx::connection connect(const DbConfig& config) {
    // connect_timeout so we do not wait forever if the database is down
    std::string conn_str = "host=" + config.host +
                           " port=" + config.port +
                           " dbname=" + config.name +
                           " user=" + config.user +
                           " password=" + config.password +
                           " connect_timeout=5";
    return pqxx::connection(conn_str);
}

}  // namespace sis
