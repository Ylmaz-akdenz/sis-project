#include <map>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "sis/options.hpp"

namespace {

const std::vector<std::string> kAllowed = {"id", "name"};

// Builds a char* array like main() gets and calls parse_options.
// args[0] is "sis", args[1] is the command, options start at index 2.
std::string run(std::vector<std::string> args,
                std::map<std::string, std::string>& out) {
    std::vector<char*> argv;
    for (std::string& a : args) {
        argv.push_back(a.data());
    }
    return sis::parse_options(static_cast<int>(argv.size()), argv.data(), 2,
                              kAllowed, out);
}

}  // namespace

TEST(ParseOptions, ReadsKeyValuePairs) {
    std::map<std::string, std::string> out;
    EXPECT_EQ(run({"sis", "add", "--id", "5", "--name", "Ali"}, out), "");
    EXPECT_EQ(out["id"], "5");
    EXPECT_EQ(out["name"], "Ali");
}

TEST(ParseOptions, AcceptsNoOptions) {
    std::map<std::string, std::string> out;
    EXPECT_EQ(run({"sis", "list"}, out), "");
    EXPECT_TRUE(out.empty());
}

TEST(ParseOptions, RejectsUnknownOption) {
    std::map<std::string, std::string> out;
    EXPECT_NE(run({"sis", "add", "--age", "20"}, out), "");
}

TEST(ParseOptions, RejectsMissingValue) {
    std::map<std::string, std::string> out;
    EXPECT_NE(run({"sis", "add", "--id"}, out), "");
}

TEST(ParseOptions, RejectsOptionAsValue) {
    std::map<std::string, std::string> out;
    EXPECT_NE(run({"sis", "add", "--id", "--name", "Ali"}, out), "");
}

TEST(ParseOptions, RejectsArgumentWithoutDashes) {
    std::map<std::string, std::string> out;
    EXPECT_NE(run({"sis", "add", "id", "5"}, out), "");
}

TEST(ParseOptions, RejectsRepeatedOption) {
    std::map<std::string, std::string> out;
    EXPECT_NE(run({"sis", "add", "--id", "5", "--id", "6"}, out), "");
}
