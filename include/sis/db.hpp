#pragma once

#include <string>

#include <pqxx/pqxx>

namespace sis {

// Database settings. They come from the environment (.env is passed to the container).
struct DbConfig {
    std::string host;
    std::string port;
    std::string name;
    std::string user;
    std::string password;
};

// Reads DB_HOST, DB_PORT, DB_NAME, DB_USER and DB_PASSWORD.
// Throws std::runtime_error if one of them is missing.
DbConfig load_db_config();

// Opens a connection to PostgreSQL. Throws if it fails.
pqxx::connection connect(const DbConfig& config);

// Creates the students table if it does not exist yet.
void create_tables(pqxx::connection& conn);

}  // namespace sis
