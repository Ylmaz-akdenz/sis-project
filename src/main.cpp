#include <iostream>
#include <string>

#include "sis/version.hpp"

namespace {

void print_usage() {
    std::cout << "Usage: sis <command> [options]\n"
              << "\n"
              << "Commands (not implemented yet):\n"
              << "  add      Add a student\n"
              << "  list     List students\n"
              << "  update   Update a student\n"
              << "  delete   Delete a student\n"
              << "\n"
              << "Options:\n"
              << "  -h, --help   Show this help\n"
              << "  --version    Show the version\n";
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc < 2) {
        print_usage();
        return 1;
    }

    const std::string arg = argv[1];

    if (arg == "-h" || arg == "--help") {
        print_usage();
        return 0;
    }

    if (arg == "--version") {
        std::cout << "sis " << sis::kVersion << '\n';
        return 0;
    }

    std::cerr << "Unknown command: " << arg << "\n\n";
    print_usage();
    return 1;
}
