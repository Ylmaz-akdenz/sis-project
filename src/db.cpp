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

void create_tables(pqxx::connection& conn) {
    // IF NOT EXISTS: running init a second time does not fail
    const char* sql =
        "CREATE TABLE IF NOT EXISTS students ("
        "  id          INTEGER PRIMARY KEY CHECK (id > 0),"
        "  name        VARCHAR(50)  NOT NULL,"
        "  surname     VARCHAR(50)  NOT NULL,"
        "  department  VARCHAR(100) NOT NULL,"
        "  email       VARCHAR(100) NOT NULL UNIQUE,"
        "  created_at  TIMESTAMP    NOT NULL DEFAULT CURRENT_TIMESTAMP,"
        "  updated_at  TIMESTAMP    NOT NULL DEFAULT CURRENT_TIMESTAMP"
        ")";

    pqxx::work tx(conn);
    tx.exec(sql);
    tx.commit();
}

void insert_student(pqxx::connection& conn, const Student& s) {
    pqxx::work tx(conn);
    // $1..$5 are parameters. The values are sent separately from the SQL text,
    // so input like O'Brien or a quote cannot change the query (no SQL injection).
    tx.exec_params(
        "INSERT INTO students (id, name, surname, department, email) "
        "VALUES ($1, $2, $3, $4, $5)",
        s.id, s.name, s.surname, s.department, s.email);
    tx.commit();
}

std::vector<Student> list_students(pqxx::connection& conn) {
    pqxx::work tx(conn);
    pqxx::result rows = tx.exec(
        "SELECT id, name, surname, department, email FROM students ORDER BY id");
    tx.commit();

    std::vector<Student> students;
    for (const auto& row : rows) {
        Student s;
        s.id = row[0].as<int>();
        s.name = row[1].as<std::string>();
        s.surname = row[2].as<std::string>();
        s.department = row[3].as<std::string>();
        s.email = row[4].as<std::string>();
        students.push_back(s);
    }
    return students;
}

bool delete_student(pqxx::connection& conn, int id) {
    pqxx::work tx(conn);
    pqxx::result r = tx.exec_params("DELETE FROM students WHERE id = $1", id);
    tx.commit();
    // affected_rows is 0 when no student had this id
    return r.affected_rows() > 0;
}

bool update_student(pqxx::connection& conn, const Student& changes) {
    pqxx::work tx(conn);

    // FOR UPDATE locks the row until commit, so nobody else can change it
    // between our read and our write
    pqxx::result old = tx.exec_params(
        "SELECT name, surname, department, email FROM students WHERE id = $1 FOR UPDATE",
        changes.id);
    if (old.empty()) {
        // no commit here: when tx goes out of scope the transaction is rolled back
        return false;
    }

    // start from the old values and replace only the fields that were given
    std::string name = old[0][0].as<std::string>();
    std::string surname = old[0][1].as<std::string>();
    std::string department = old[0][2].as<std::string>();
    std::string email = old[0][3].as<std::string>();
    if (!changes.name.empty()) {
        name = changes.name;
    }
    if (!changes.surname.empty()) {
        surname = changes.surname;
    }
    if (!changes.department.empty()) {
        department = changes.department;
    }
    if (!changes.email.empty()) {
        email = changes.email;
    }

    tx.exec_params(
        "UPDATE students SET name = $2, surname = $3, department = $4, email = $5, "
        "updated_at = CURRENT_TIMESTAMP WHERE id = $1",
        changes.id, name, surname, department, email);
    tx.commit();
    return true;
}

}  // namespace sis
