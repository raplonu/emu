#include <gtest/gtest.h>
#include <emu/associative_container.hpp>
#include <emu/cstring_view.hpp>

#include <string>
#include <string_view>

namespace
{

    // emu::map — transparent comparator

    TEST(EmuMap, BasicInsertFind)
    {
        emu::map<std::string, int> m;
        m["hello"] = 1;
        m["world"] = 2;
        EXPECT_EQ(m.at("hello"), 1);
        EXPECT_EQ(m.size(), 2u);
    }

    TEST(EmuMap, HeterogeneousLookup)
    {
        emu::map<std::string, int> m;
        m["alpha"] = 10;
        m["beta"]  = 20;

        // find with string_view — no std::string construction
        auto it = m.find(std::string_view{"alpha"});
        ASSERT_NE(it, m.end());
        EXPECT_EQ(it->second, 10);

        EXPECT_EQ(m.find(std::string_view{"gamma"}), m.end());
    }

    // emu::set — transparent comparator

    TEST(EmuSet, BasicInsertCount)
    {
        emu::set<std::string> s;
        s.insert("foo");
        s.insert("bar");
        EXPECT_EQ(s.size(), 2u);
        EXPECT_EQ(s.count("foo"), 1u);
    }

    TEST(EmuSet, HeterogeneousLookup)
    {
        emu::set<std::string> s;
        s.insert("one");
        s.insert("two");

        EXPECT_NE(s.find(std::string_view{"one"}), s.end());
        EXPECT_EQ(s.find(std::string_view{"three"}), s.end());
    }

    // emu::unordered_map — transparent hash + equality for string-like keys

    TEST(EmuUnorderedMap, BasicInsertFind)
    {
        emu::unordered_map<std::string_view, int> m;
        m["hello"] = 1;
        m["world"] = 2;
        EXPECT_EQ(m.at("hello"), 1);
        EXPECT_EQ(m.size(), 2u);
    }

    TEST(EmuUnorderedMap, HeterogeneousLookupStringView)
    {
        emu::unordered_map<std::string_view, int> m;
        m["alpha"] = 1;
        m["beta"]  = 2;

        // find with const char* — hash and equality are both transparent
        auto it = m.find("alpha");
        ASSERT_NE(it, m.end());
        EXPECT_EQ(it->second, 1);

        EXPECT_EQ(m.find("gamma"), m.end());
    }

    TEST(EmuUnorderedMap, HeterogeneousLookupCStringView)
    {
        emu::unordered_map<emu::cstring_view, int> m;
        m[emu::cstring_view{"one"}] = 1;
        m[emu::cstring_view{"two"}] = 2;

        // find with const char* — cstring_view hash is transparent
        auto it = m.find("one");
        ASSERT_NE(it, m.end());
        EXPECT_EQ(it->second, 1);
    }

    // emu::unordered_set — transparent hash only; equality is std::equal_to<Key>

    TEST(EmuUnorderedSet, BasicInsertCount)
    {
        emu::unordered_set<std::string_view> s;
        s.insert("foo");
        s.insert("bar");
        EXPECT_EQ(s.size(), 2u);
        EXPECT_EQ(s.count("foo"), 1u);
    }

    // Heterogeneous lookup requires std::equal_to<> to be passed explicitly for unordered_set.
    TEST(EmuUnorderedSet, HeterogeneousLookupWithExplicitTransparentEqual)
    {
        std::unordered_set<emu::cstring_view,
                           emu::hash<emu::cstring_view>,
                           std::equal_to<>> s;
        s.insert(emu::cstring_view{"hello"});

        // find with const char* works once std::equal_to<> is provided
        EXPECT_NE(s.find("hello"), s.end());
        EXPECT_EQ(s.find("world"), s.end());
    }

} // namespace
