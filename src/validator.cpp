#include "sis/validator.hpp"

#include <cctype>

namespace sis {

std::string check_id(const std::string& text) {
    if (text.empty()) {
        return "id is required";
    }
    // only digits, so "-5", "3.2" and "12abc" are rejected
    for (char c : text) {
        if (!std::isdigit(static_cast<unsigned char>(c))) {
            return "id must be a positive whole number";
        }
    }
    // up to 9 digits fits in an int, longer numbers could overflow
    if (text.size() > 9) {
        return "id is too large";
    }
    if (std::stoi(text) <= 0) {
        return "id must be greater than 0";
    }
    return "";
}

std::string check_name(const std::string& value, const std::string& field) {
    if (value.empty()) {
        return field + " is required";
    }
    if (value.size() > 50) {
        return field + " must be at most 50 characters";
    }
    for (char c : value) {
        if (std::isdigit(static_cast<unsigned char>(c))) {
            return field + " must not contain digits";
        }
    }
    return "";
}

std::string check_department(const std::string& value) {
    if (value.empty()) {
        return "department is required";
    }
    if (value.size() > 100) {
        return "department must be at most 100 characters";
    }
    return "";
}

std::string check_email(const std::string& value) {
    const std::string format_error = "email must look like name@example.com";

    if (value.empty()) {
        return "email is required";
    }
    if (value.size() > 100) {
        return "email must be at most 100 characters";
    }
    if (value.find(' ') != std::string::npos) {
        return "email must not contain spaces";
    }

    // exactly one @, and something before it
    size_t at = value.find('@');
    if (at == std::string::npos || at == 0) {
        return format_error;
    }
    if (value.find('@', at + 1) != std::string::npos) {
        return format_error;
    }

    // a dot after the @, not right after it and not at the end
    size_t dot = value.find('.', at);
    if (dot == std::string::npos || dot == at + 1) {
        return format_error;
    }
    if (value.back() == '.') {
        return format_error;
    }
    return "";
}

}  // namespace sis
