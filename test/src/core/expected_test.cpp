#include <gtest/gtest.h>
#include <emu/expected.hpp>

namespace
{
    // EMU_TRUE_OR_RETURN_ERROR / EMU_TRUE_OR_RETURN_UN_ERROR propagate the error held by an
    // `expected`, either as the bare error value (for functions returning `E` directly, e.g.
    // `std::error_code`-style APIs) or wrapped in `emu::unexpected` (for functions returning
    // `expected<T, E>`).

    TEST(Expected, TrueOrReturnError)
    {
        // Function returns the bare error type directly, not wrapped in `expected`.
        auto test = [](emu::expected<int, char> e) -> char {
            EMU_TRUE_OR_RETURN_ERROR(e);
            return 'o';
        };

        EXPECT_EQ(test(42), 'o');
        EXPECT_EQ(test(emu::unexpected('x')), 'x');
    }

    TEST(Expected, TrueOrReturnUnError)
    {
        auto test = [](emu::expected<int, char> e) -> emu::expected<int, char> {
            EMU_TRUE_OR_RETURN_UN_ERROR(e);
            return *e * 2;
        };

        auto ok = test(42);
        ASSERT_TRUE(ok.has_value());
        EXPECT_EQ(*ok, 84);

        auto ko = test(emu::unexpected('x'));
        ASSERT_FALSE(ko.has_value());
        EXPECT_EQ(ko.error(), 'x');
    }

    TEST(Expected, UnwrapOrReturnError)
    {
        // Function returns the bare error type directly; on success the unwrapped value is used.
        auto test = [](emu::expected<char, char> e) -> char {
            auto c = EMU_UNWRAP_OR_RETURN_ERROR(e);
            return c;
        };

        EXPECT_EQ(test('a'), 'a');
        EXPECT_EQ(test(emu::unexpected('x')), 'x');
    }

    TEST(Expected, UnwrapOrReturnUnError)
    {
        auto test = [](emu::expected<int, char> e) -> emu::expected<int, char> {
            auto i = EMU_UNWRAP_OR_RETURN_UN_ERROR(e);
            return i * 2;
        };

        auto ok = test(42);
        ASSERT_TRUE(ok.has_value());
        EXPECT_EQ(*ok, 84);

        auto ko = test(emu::unexpected('x'));
        ASSERT_FALSE(ko.has_value());
        EXPECT_EQ(ko.error(), 'x');
    }

} // namespace
