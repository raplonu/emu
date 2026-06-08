#include <gtest/gtest.h>

#include <emu/pybind11/capsule.hpp>

#include <test_utility/spy.hpp>

#include <pybind11/embed.h>

namespace py = pybind11;

namespace
{

    TEST(PybindCapsule, FromConstRefSharesOwnership)
    {
        emu_test::spy_flag flag;

        emu::capsule cap;
        cap.emplace<emu_test::Spy>(&flag);

        EXPECT_EQ(cap.use_count(), 1);

        {
            py::capsule py_cap = emu::to_py_capsule(cap);

            // `cap` is still valid and now shares ownership with `py_cap`.
            EXPECT_EQ(cap.use_count(), 2);
            EXPECT_FALSE(flag.destroyed);
        }

        // `py_cap` released its hold: back to a single owner.
        EXPECT_EQ(cap.use_count(), 1);
        EXPECT_FALSE(flag.destroyed);
    }

    TEST(PybindCapsule, FromRValueTransfersOwnership)
    {
        emu_test::spy_flag flag;

        emu::capsule cap;
        cap.emplace<emu_test::Spy>(&flag);

        EXPECT_EQ(cap.use_count(), 1);

        {
            py::capsule py_cap = emu::to_py_capsule(std::move(cap));

            // Ownership has been transferred away from `cap`.
            EXPECT_EQ(cap.use_count(), 0);
            EXPECT_FALSE(flag.destroyed);
        }

        // `py_cap` was the sole owner: destroying it destroys the held value.
        EXPECT_TRUE(flag.destroyed);
    }

} // namespace
