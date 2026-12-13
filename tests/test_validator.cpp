#include <string>

#include <gtest/gtest.h>

#include "sis/validator.hpp"

using sis::check_department;
using sis::check_email;
using sis::check_id;
using sis::check_name;

// An empty string means the value is valid.

TEST(CheckId, AcceptsPositiveNumbers) {
    EXPECT_EQ(check_id("1"), "");
    EXPECT_EQ(check_id("42"), "");
    EXPECT_EQ(check_id("123456789"), "");
}

TEST(CheckId, RejectsBadValues) {
    EXPECT_NE(check_id(""), "");
    EXPECT_NE(check_id("0"), "");
    EXPECT_NE(check_id("-5"), "");
    EXPECT_NE(check_id("12a"), "");
    EXPECT_NE(check_id("1234567890"), "");
}

TEST(CheckName, AcceptsNormalNames) {
    EXPECT_EQ(check_name("Ali", "name"), "");
    EXPECT_EQ(check_name(std::string(50, 'a'), "name"), "");
}

TEST(CheckName, RejectsBadValues) {
    EXPECT_NE(check_name("", "name"), "");
    EXPECT_NE(check_name("Ali2", "name"), "");
    EXPECT_NE(check_name(std::string(51, 'a'), "name"), "");
}

TEST(CheckDepartment, AcceptsAndRejects) {
    EXPECT_EQ(check_department("Computer Engineering"), "");
    EXPECT_NE(check_department(""), "");
    EXPECT_NE(check_department(std::string(101, 'a')), "");
}

TEST(CheckEmail, AcceptsValidEmail) {
    EXPECT_EQ(check_email("ali@school.edu"), "");
}

TEST(CheckEmail, RejectsBadValues) {
    EXPECT_NE(check_email(""), "");
    EXPECT_NE(check_email("ali school@school.edu"), "");
    EXPECT_NE(check_email("alischool.edu"), "");
    EXPECT_NE(check_email("@school.edu"), "");
    EXPECT_NE(check_email("ali@@school.edu"), "");
    EXPECT_NE(check_email("ali@school"), "");
    EXPECT_NE(check_email("ali@.edu"), "");
    EXPECT_NE(check_email("ali@school.edu."), "");
    EXPECT_NE(check_email(std::string(95, 'a') + "@b.com"), "");
}
