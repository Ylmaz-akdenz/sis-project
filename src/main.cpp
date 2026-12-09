#include <iostream>
#include <string>

#include <pqxx/pqxx>

#include "sis/db.hpp"
#include "sis/validator.hpp"
#include "sis/version.hpp"

namespace {

void print_usage() {
    std::cout << "Usage: sis <command> [options]\n"
              << "\n"
              << "Commands:\n"
              << "  init     Create the students table\n"
              << "  ping     Check the connection to the database\n"
              << "  add      Add a student: sis add <id> <name> <surname> <department> <email>\n"
              << "\n"
              << "Commands (not implemented yet):\n"
              << "  list     List students\n"
              << "  update   Update a student\n"
              << "  delete   Delete a student\n"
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

// sis add <id> <name> <surname> <department> <email>
// For now it only checks the input. Saving to the database comes next.
int run_add(int argc, char* argv[]) {
    if (argc != 7) {
        std::cerr << "Usage: sis add <id> <name> <surname> <department> <email>\n";
        return 1;
    }

    std::string id_text = argv[2];
    std::string name = argv[3];
    std::string surname = argv[4];
    std::string department = argv[5];
    std::string email = argv[6];

    // stop at the first problem and show it
    std::string error = sis::check_id(id_text);
    if (error.empty()) {
        error = sis::check_name(name, "name");
    }
    if (error.empty()) {
        error = sis::check_name(surname, "surname");
    }
    if (error.empty()) {
        error = sis::check_department(department);
    }
    if (error.empty()) {
        error = sis::check_email(email);
    }

    if (!error.empty()) {
        std::cerr << "Invalid input: " << error << "\n";
        return 2;
    }

    std::cout << "Input is valid (saving is not implemented yet)\n";
    return 0;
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

    std::cerr << "Unknown command: " << command << "\n";
    print_usage();
    return 1;
}
