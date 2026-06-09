#include <gtest/gtest.h>
#include <emu/hash.hpp>
#include <emu/cstring_view.hpp>

#include <string>
#include <string_view>
#include <unordered_map>

namespace
{
    // string_hash produces the same value regardless of input string type
    TEST(StringHash, ConsistentAcrossTypes)
    {
        emu::string_hash<char, std::char_traits<char>> h;
        const char*      cstr  = "hello";
        std::string_view sv    = "hello";
        emu::cstring_view csv  = "hello";
        std::string      str   = "hello";

        const auto expected = h(sv);
        EXPECT_EQ(h(cstr), expected);
        EXPECT_EQ(h(csv),  expected);
        EXPECT_EQ(h(str),  expected);
    }

    TEST(StringHash, DifferentStringsProduceDifferentHashes)
    {
        emu::string_hash<char, std::char_traits<char>> h;
        EXPECT_NE(h("foo"), h("bar"));
    }

    TEST(StringHash, IsTransparentDefined)
    {
        // is_transparent must exist for heterogeneous lookup to be enabled
        static_assert(std::is_void_v<emu::string_hash<char, std::char_traits<char>>::is_transparent>);
    }

    // emu::hash<T> falls back to std::hash<T> for non-string types
    TEST(EmuHash, FallbackForNonStringType)
    {
        emu::hash<int> h;
        EXPECT_EQ(h(42), std::hash<int>{}(42));
    }

    // emu::hash specialization picks up string views
    TEST(EmuHash, StringViewSpecialization)
    {
        emu::hash<std::string_view> h;
        std::string_view sv = "world";
        emu::hash<std::string_view>::hash_type hbase;
        EXPECT_EQ(h(sv), hbase(sv));
    }

    TEST(EmuHash, CStringViewSpecialization)
    {
        emu::hash<emu::cstring_view> h;
        emu::cstring_view csv = "world";
        EXPECT_EQ(h(csv), std::hash<std::string_view>{}("world"));
    }

    // Heterogeneous lookup: find with const char* in a map keyed by std::string_view
    TEST(EmuHash, HeterogeneousLookupInUnorderedMap)
    {
        std::unordered_map<std::string_view, int, emu::hash<std::string_view>, std::equal_to<>> m;
        m["alpha"] = 1;
        m["beta"]  = 2;

        // find with const char* — no std::string_view construction required
        auto it = m.find("alpha");
        ASSERT_NE(it, m.end());
        EXPECT_EQ(it->second, 1);

        it = m.find("gamma");
        EXPECT_EQ(it, m.end());
    }

    // Heterogeneous lookup with cstring_view keys
    TEST(EmuHash, HeterogeneousLookupWithCStringView)
    {
        std::unordered_map<emu::cstring_view, int, emu::hash<emu::cstring_view>, std::equal_to<>> m;
        m[emu::cstring_view{"one"}]   = 1;
        m[emu::cstring_view{"two"}]   = 2;

        // Lookup with raw const char*
        const char* key = "one";
        auto it = m.find(key);
        ASSERT_NE(it, m.end());
        EXPECT_EQ(it->second, 1);
    }

} // namespace
