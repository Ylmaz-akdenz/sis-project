#pragma once

#include <string>

namespace sis {

// Each function returns an empty string if the value is valid,
// otherwise a short message that can be shown to the user.
std::string check_id(const std::string& text);
std::string check_name(const std::string& value, const std::string& field);
std::string check_department(const std::string& value);
std::string check_email(const std::string& value);

}  // namespace sis
