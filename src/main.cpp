#include <iomanip>
#include <iostream>
#include <map>
#include <string>
#include <vector>

#include <pqxx/pqxx>

#include "sis/db.hpp"
#include "sis/options.hpp"
#include "sis/validator.hpp"
#include "sis/version.hpp"

namespace {

void print_usage() {
    std::cout << "Usage: sis <command> [options]\n"
              << "\n"
              << "Commands:\n"
              << "  init     Create the students table\n"
              << "  ping     Check the connection to the database\n"
              << "  add      Add a student\n"
              << "           sis add --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu\n"
              << "  list     List all students\n"
              << "  update   Update a student, only the given fields change\n"
              << "           sis update --id 1001 --email ali.yilmaz@school.edu\n"
              << "  delete   Delete a student: sis delete --id 1001\n"
              << "\n"
              << "Options:\n"
              << "  -h, --help   Show this help\n"
              << "  --version    Show the version\n";
}

// Connects to the database and prints the server version.
// Returns 0 if it works, 3 if the database cannot be reached.
int run_ping() {
    try {
        sis::DbConfig config = sis::load_db_config();
        pqxx::connection conn = sis::connect(config);

        pqxx::work tx(conn);
        pqxx::result r = tx.exec("SELECT version()");
        tx.commit();

        std::cout << "Connected to " << config.name << " on "
                  << config.host << ":" << config.port << "\n";
        std::cout << r[0][0].as<std::string>() << "\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Database error: " << e.what() << "\n";
        return 3;
    }
}

// Creates the students table. Safe to run more than once.
int run_init() {
    try {
        sis::DbConfig config = sis::load_db_config();
        pqxx::connection conn = sis::connect(config);
        sis::create_tables(conn);
        std::cout << "Table students is ready\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Database error: " << e.what() << "\n";
        return 3;
    }
}

// sis add --id <id> --name <name> --surname <surname> --dept <department> --email <email>
int run_add(int argc, char* argv[]) {
    const std::vector<std::string> keys = {"id", "name", "surname", "dept", "email"};
    std::map<std::string, std::string> opts;

    std::string error = sis::parse_options(argc, argv, 2, keys, opts);
    if (error.empty()) {
        // every option is required for add
        for (const std::string& key : keys) {
            if (opts.count(key) == 0) {
                error = "missing --" + key;
                break;
            }
        }
    }
    if (!error.empty()) {
        std::cerr << "Usage error: " << error << "\n";
        std::cerr << "Usage: sis add --id <id> --name <name> --surname <surname> "
                     "--dept <department> --email <email>\n";
        return 1;
    }

    // stop at the first problem and show it
    error = sis::check_id(opts["id"]);
    if (error.empty()) {
        error = sis::check_name(opts["name"], "name");
    }
    if (error.empty()) {
        error = sis::check_name(opts["surname"], "surname");
    }
    if (error.empty()) {
        error = sis::check_department(opts["dept"]);
    }
    if (error.empty()) {
        error = sis::check_email(opts["email"]);
    }
    if (!error.empty()) {
        std::cerr << "Invalid input: " << error << "\n";
        return 2;
    }

    sis::Student s;
    s.id = std::stoi(opts["id"]);
    s.name = opts["name"];
    s.surname = opts["surname"];
    s.department = opts["dept"];
    s.email = opts["email"];

    try {
        sis::DbConfig config = sis::load_db_config();
        pqxx::connection conn = sis::connect(config);
        sis::insert_student(conn, s);
        std::cout << "Added student " << s.id << " (" << s.name << " " << s.surname << ")\n";
        return 0;
    } catch (const pqxx::unique_violation& e) {
        // the database tells us which unique rule was broken
        std::string msg = e.what();
        if (msg.find("students_email_key") != std::string::npos) {
            std::cerr << "Invalid input: a student with email " << s.email << " already exists\n";
        } else {
            std::cerr << "Invalid input: a student with id " << s.id << " already exists\n";
        }
        return 2;
    } catch (const std::exception& e) {
        std::cerr << "Database error: " << e.what() << "\n";
        return 3;
    }
}

// sis list
int run_list(int argc) {
    if (argc != 2) {
        std::cerr << "Usage: sis list\n";
        return 1;
    }

    try {
        sis::DbConfig config = sis::load_db_config();
        pqxx::connection conn = sis::connect(config);
        std::vector<sis::Student> students = sis::list_students(conn);

        if (students.empty()) {
            std::cout << "No students found\n";
            return 0;
        }

        std::cout << std::left
                  << std::setw(10) << "ID"
                  << std::setw(15) << "NAME"
                  << std::setw(15) << "SURNAME"
                  << std::setw(25) << "DEPARTMENT"
                  << "EMAIL" << "\n";
        for (const sis::Student& s : students) {
            std::cout << std::setw(10) << s.id
                      << std::setw(15) << s.name
                      << std::setw(15) << s.surname
                      << std::setw(25) << s.department
                      << s.email << "\n";
        }
        std::cout << students.size() << " student(s)\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Database error: " << e.what() << "\n";
        return 3;
    }
}

// sis delete --id <id>
int run_delete(int argc, char* argv[]) {
    std::map<std::string, std::string> opts;
    std::string error = sis::parse_options(argc, argv, 2, {"id"}, opts);
    if (error.empty() && opts.count("id") == 0) {
        error = "missing --id";
    }
    if (!error.empty()) {
        std::cerr << "Usage error: " << error << "\n";
        std::cerr << "Usage: sis delete --id <id>\n";
        return 1;
    }

    error = sis::check_id(opts["id"]);
    if (!error.empty()) {
        std::cerr << "Invalid input: " << error << "\n";
        return 2;
    }
    int id = std::stoi(opts["id"]);

    try {
        sis::DbConfig config = sis::load_db_config();
        pqxx::connection conn = sis::connect(config);
        if (!sis::delete_student(conn, id)) {
            std::cerr << "Invalid input: no student with id " << id << "\n";
            return 2;
        }
        std::cout << "Deleted student " << id << "\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Database error: " << e.what() << "\n";
        return 3;
    }
}

// sis update --id <id> [--name <name>] [--surname <surname>] [--dept <department>] [--email <email>]
int run_update(int argc, char* argv[]) {
    std::map<std::string, std::string> opts;
    std::string error = sis::parse_options(argc, argv, 2,
                                           {"id", "name", "surname", "dept", "email"}, opts);
    if (error.empty() && opts.count("id") == 0) {
        error = "missing --id";
    }
    if (error.empty() && opts.size() < 2) {
        error = "give at least one field to change (--name, --surname, --dept or --email)";
    }
    if (!error.empty()) {
        std::cerr << "Usage error: " << error << "\n";
        std::cerr << "Usage: sis update --id <id> [--name <name>] [--surname <surname>] "
                     "[--dept <department>] [--email <email>]\n";
        return 1;
    }

    // only check the fields that were given
    error = sis::check_id(opts["id"]);
    if (error.empty() && opts.count("name") > 0) {
        error = sis::check_name(opts["name"], "name");
    }
    if (error.empty() && opts.count("surname") > 0) {
        error = sis::check_name(opts["surname"], "surname");
    }
    if (error.empty() && opts.count("dept") > 0) {
        error = sis::check_department(opts["dept"]);
    }
    if (error.empty() && opts.count("email") > 0) {
        error = sis::check_email(opts["email"]);
    }
    if (!error.empty()) {
        std::cerr << "Invalid input: " << error << "\n";
        return 2;
    }

    // fields that were not given stay empty, update_student keeps their old value
    sis::Student changes;
    changes.id = std::stoi(opts["id"]);
    if (opts.count("name") > 0) {
        changes.name = opts["name"];
    }
    if (opts.count("surname") > 0) {
        changes.surname = opts["surname"];
    }
    if (opts.count("dept") > 0) {
        changes.department = opts["dept"];
    }
    if (opts.count("email") > 0) {
        changes.email = opts["email"];
    }

    try {
        sis::DbConfig config = sis::load_db_config();
        pqxx::connection conn = sis::connect(config);
        if (!sis::update_student(conn, changes)) {
            std::cerr << "Invalid input: no student with id " << changes.id << "\n";
            return 2;
        }
        std::cout << "Updated student " << changes.id << "\n";
        return 0;
    } catch (const pqxx::unique_violation& e) {
        std::cerr << "Invalid input: a student with email " << changes.email << " already exists\n";
        return 2;
    } catch (const std::exception& e) {
        std::cerr << "Database error: " << e.what() << "\n";
        return 3;
    }
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc < 2) {
        print_usage();
        return 1;
    }

    std::string command = argv[1];

    if (command == "-h" || command == "--help") {
        print_usage();
        return 0;
    }
    if (command == "--version") {
        std::cout << "sis " << sis::kVersion << "\n";
        return 0;
    }
    if (command == "ping") {
        return run_ping();
    }
    if (command == "init") {
        return run_init();
    }
    if (command == "add") {
        return run_add(argc, argv);
    }
    if (command == "list") {
        return run_list(argc);
    }
    if (command == "delete") {
        return run_delete(argc, argv);
    }
    if (command == "update") {
        return run_update(argc, argv);
    }

    std::cerr << "Unknown command: " << command << "\n";
    print_usage();
    return 1;
}
