#include <gtest/gtest.h>
#include <emu/cstring_view.hpp>

#include <fmt/format.h>

#include <compare>
#include <string>
#include <string_view>
#include <unordered_set>

namespace
{
    TEST(CStringView, DefaultConstruct)
    {
        const emu::cstring_view csv;
        EXPECT_TRUE(csv.empty());
        EXPECT_EQ(csv.size(), 0u);
        EXPECT_EQ(csv.c_str(), nullptr);
    }

    TEST(CStringView, FromLiteral)
    {
        const emu::cstring_view csv("Hello, World!");
        EXPECT_EQ(csv.size(), 13);
        EXPECT_EQ(csv[0], 'H');
        EXPECT_EQ(csv[12], '!');
    }

    TEST(CStringView, FromString)
    {
        const std::string str = "Hello, World!";
        const emu::cstring_view csv(str);
        EXPECT_EQ(csv.size(), 13);
        EXPECT_EQ(csv[0], 'H');
        EXPECT_EQ(csv[12], '!');
    }

    TEST(CStringView, NullTerminatedTaggedFromPointerAndCount)
    {
        const char* s = "Hello";
        const emu::cstring_view csv(emu::null_terminated, s, 5);
        EXPECT_EQ(csv.size(), 5u);
        EXPECT_STREQ(csv.c_str(), "Hello");
    }

    TEST(CStringView, NullTerminatedTaggedFromStringView)
    {
        const std::string str = "Hello";
        const std::string_view sv(str);
        const emu::cstring_view csv(emu::null_terminated, sv);
        EXPECT_EQ(csv.size(), 5u);
        EXPECT_STREQ(csv.c_str(), "Hello");
    }

    TEST(CStringView, CStr)
    {
        const emu::cstring_view csv("test");
        EXPECT_STREQ(csv.c_str(), "test");
        EXPECT_EQ(csv.c_str()[csv.size()], '\0');
    }

    TEST(CStringView, SubstrSuffix)
    {
        const emu::cstring_view csv("Hello, World!");
        const emu::cstring_view suffix = csv.substr(7);
        EXPECT_EQ(suffix.size(), 6u);
        EXPECT_STREQ(suffix.c_str(), "World!");
    }

    TEST(CStringView, SubstrWithLength)
    {
        const emu::cstring_view csv("Hello, World!");
        const std::string_view sub = csv.substr(0, 5);
        EXPECT_EQ(sub, "Hello");
        EXPECT_EQ(sub.size(), 5u);
    }

    TEST(CStringView, ConversionToStringView)
    {
        const emu::cstring_view csv("test");
        const std::string_view sv = csv;
        EXPECT_EQ(sv, "test");
    }

    TEST(CStringView, Comparison)
    {
        const emu::cstring_view a("abc");
        const emu::cstring_view b("abd");
        const emu::cstring_view c("abc");
        EXPECT_TRUE(std::is_lt(a <=> b));
        EXPECT_TRUE(std::is_gt(b <=> a));
        EXPECT_TRUE(std::is_eq(a <=> c));
    }

    TEST(CStringView, Hash)
    {
        const emu::cstring_view csv("hello");
        const std::string_view sv("hello");
        EXPECT_EQ(std::hash<emu::cstring_view>{}(csv),
                  std::hash<std::string_view>{}(sv));
    }

    TEST(CStringView, UsableInUnorderedSet)
    {
        std::unordered_set<emu::cstring_view> set;
        set.insert(emu::cstring_view("a"));
        set.insert(emu::cstring_view("b"));
        set.insert(emu::cstring_view("a"));
        EXPECT_EQ(set.size(), 2u);
    }

    TEST(CStringView, UDL)
    {
        using namespace emu::literals;
        const auto csv = "hello"_csv;
        EXPECT_EQ(csv.size(), 5u);
        EXPECT_STREQ(csv.c_str(), "hello");
    }

    TEST(CStringView, Format)
    {
        const emu::cstring_view csv("Hello, World!");
        const std::string str = fmt::format("{}", csv);
        EXPECT_EQ(str, "Hello, World!");
    }

} // namespace
