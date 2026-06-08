#include <gtest/gtest.h>

#include <emu/detail/mdspan_types.hpp>
#include <emu/mdspan.hpp>

#include <span>

using namespace emu;

namespace
{

    TEST(MdspanTypes, AccessorConceptTest)
    {
        static_assert(cpts::accessor<      emu::default_accessor<int>      >);
        static_assert(cpts::accessor<      emu::default_accessor<const int>>);
        static_assert(cpts::accessor<const emu::default_accessor<int>      >);

        static_assert(not cpts::accessor<int>);
        static_assert(not cpts::accessor<int*>);
        static_assert(not cpts::accessor<std::span<int>>);
        static_assert(not cpts::accessor<emu::mdspan_2d<int>>);
    }

    TEST(MdspanTypes, HasAccessorConceptTest)
    {
        static_assert(cpts::has_accessor<      emu::mdspan_2d<int>      >);
        static_assert(cpts::has_accessor<      emu::mdspan_2d<const int>>);
        static_assert(cpts::has_accessor<const emu::mdspan_2d<int>      >);

        static_assert(not cpts::has_accessor<int>);
        static_assert(not cpts::has_accessor<std::span<int>>);
        static_assert(not cpts::has_accessor<emu::default_accessor<int>>);
    }

} // namespace
