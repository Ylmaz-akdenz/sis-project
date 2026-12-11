#pragma once

#include <string>
#include <vector>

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

// One row of the students table.
struct Student {
    int id = 0;
    std::string name;
    std::string surname;
    std::string department;
    std::string email;
};

// Reads DB_HOST, DB_PORT, DB_NAME, DB_USER and DB_PASSWORD.
// Throws std::runtime_error if one of them is missing.
DbConfig load_db_config();

// Opens a connection to PostgreSQL. Throws if it fails.
pqxx::connection connect(const DbConfig& config);

// Creates the students table if it does not exist yet.
void create_tables(pqxx::connection& conn);

// Inserts one student. Throws pqxx::unique_violation if the id or email already exists.
void insert_student(pqxx::connection& conn, const Student& s);

// Returns all students ordered by id.
std::vector<Student> list_students(pqxx::connection& conn);

// Deletes the student with this id. Returns false if there was no such student.
bool delete_student(pqxx::connection& conn, int id);

// Updates the student with changes.id. Empty fields in "changes" keep their old value.
// Everything runs in one transaction. Returns false if there is no such student.
bool update_student(pqxx::connection& conn, const Student& changes);

}  // namespace sis
