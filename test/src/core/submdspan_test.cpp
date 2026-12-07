#include <gtest/gtest.h>
#include <emu/submdspan.hpp>

#include <emu/mdspan.hpp>
#include <emu/mdcontainer.hpp>
#include <emu/host/mdspan.hpp>
#include <emu/host/mdcontainer.hpp>

#if defined(__cpp_multidimensional_subscript)
  #define MDACCESS(mds, ...) (mds)[__VA_ARGS__]
#else
  #define MDACCESS(mds, ...) (mds)(__VA_ARGS__)
#endif

namespace
{
    TEST(SubMdSpan, KeelWhole)
    {
        int data[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
        emu::mdspan m(data, 3, 4);

        EXPECT_EQ(m.rank(), 2);
        EXPECT_EQ(m.extent(0), 3);
        EXPECT_EQ(m.extent(1), 4);

        auto sub = emu::submdspan(m);

        EXPECT_EQ(sub.rank(), 2);
        EXPECT_EQ(sub.extent(0), 3);
        EXPECT_EQ(sub.extent(1), 4);

        EXPECT_EQ(m.data_handle(), sub.data_handle());

    }

    TEST(SubMdSpan, KeelWholeDeductionGuide)
    {
        int data[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
        emu::mdspan m(data, 3, 4);

        EXPECT_EQ(m.rank(), 2);
        EXPECT_EQ(m.extent(0), 3);
        EXPECT_EQ(m.extent(1), 4);

        // rely on deduction guide
        emu::mdspan sub = emu::submdspan(m);

        EXPECT_EQ(sub.rank(), 2);
        EXPECT_EQ(sub.extent(0), 3);
        EXPECT_EQ(sub.extent(1), 4);

        EXPECT_EQ(m.data_handle(), sub.data_handle());
    }

    TEST(SubMdSpan, CloseOuterDimension)
    {
        int data[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
        emu::mdspan m(data, 3, 4);

        EXPECT_EQ(m.rank(), 2);
        EXPECT_EQ(m.extent(0), 3);
        EXPECT_EQ(m.extent(1), 4);

        auto sub = emu::submdspan(m, emu::full_extent, 0);

        EXPECT_EQ(sub.rank(), 1);
        EXPECT_EQ(sub.extent(0), 3);

        EXPECT_EQ(m.data_handle(), sub.data_handle());
    }

    TEST(SubMdSpan, CloseInnerDimension)
    {
        int data[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
        emu::mdspan m(data, 3, 4);

        EXPECT_EQ(m.rank(), 2);
        EXPECT_EQ(m.extent(0), 3);
        EXPECT_EQ(m.extent(1), 4);

        auto sub = emu::submdspan(m, 0, emu::full_extent);

        EXPECT_EQ(sub.rank(), 1);
        EXPECT_EQ(sub.extent(0), 4);

        EXPECT_EQ(m.data_handle(), sub.data_handle());
    }

    TEST(SubMdSpan, CloseInnerDimensionWithOffset)
    {
        int data[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
        emu::mdspan m(data, 3, 4);

        EXPECT_EQ(m.rank(), 2);
        EXPECT_EQ(m.extent(0), 3);
        EXPECT_EQ(m.extent(1), 4);

        auto sub = emu::submdspan(m, 1, emu::full_extent);

        EXPECT_EQ(sub.rank(), 1);
        EXPECT_EQ(sub.extent(0), 4);

        {
            auto lhs = MDACCESS(m, 1, 0);
            auto rhs = MDACCESS(sub, 0);
            EXPECT_EQ(lhs, rhs);
        }
        {
            auto lhs = MDACCESS(m, 1, 1);
            auto rhs = MDACCESS(sub, 1);
            EXPECT_EQ(lhs, rhs);
        }
    }

    TEST(SubMdSpan, OuterStrides)
    {
        int data[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
        emu::mdspan m(data, 3, 4);

        EXPECT_EQ(m.rank(), 2);
        EXPECT_EQ(m.extent(0), 3);
        EXPECT_EQ(m.extent(1), 4);

        auto sub = emu::submdspan(m, emu::full_extent, std::pair{1, 3});

        EXPECT_EQ(sub.rank(), 2);
        EXPECT_EQ(sub.extent(0), 3);
        EXPECT_EQ(sub.extent(1), 2);

        {
            auto lhs = MDACCESS(m, 0, 1);
            auto rhs = MDACCESS(sub, 0, 0);
            EXPECT_EQ(lhs, rhs);
        }
        {
            auto lhs = MDACCESS(m, 0, 2);
            auto rhs = MDACCESS(sub, 0, 1);
            EXPECT_EQ(lhs, rhs);
        }
        {
            auto lhs = MDACCESS(m, 1, 1);
            auto rhs = MDACCESS(sub, 1, 0);
            EXPECT_EQ(lhs, rhs);
        }
        {
            auto lhs = MDACCESS(m, 1, 2);
            auto rhs = MDACCESS(sub, 1, 1);
            EXPECT_EQ(lhs, rhs);
        }
    }

    TEST(SubMdSpan, InnerStrides)
    {
        int data[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
        emu::mdspan m(data, 3, 4);

        EXPECT_EQ(m.rank(), 2);
        EXPECT_EQ(m.extent(0), 3);
        EXPECT_EQ(m.extent(1), 4);

        auto sub = emu::submdspan(m, std::pair{1, 3}, emu::full_extent);

        EXPECT_EQ(sub.rank(), 2);
        EXPECT_EQ(sub.extent(0), 2);
        EXPECT_EQ(sub.extent(1), 4);

        {
            auto lhs = MDACCESS(m, 1, 0);
            auto rhs = MDACCESS(sub, 0, 0);
            EXPECT_EQ(lhs, rhs);
        }
        {
            auto lhs = MDACCESS(m, 1, 1);
            auto rhs = MDACCESS(sub, 0, 1);
            EXPECT_EQ(lhs, rhs);
        }
        {
            auto lhs = MDACCESS(m, 2, 0);
            auto rhs = MDACCESS(sub, 1, 0);
            EXPECT_EQ(lhs, rhs);
        }
        {
            auto lhs = MDACCESS(m, 2, 1);
            auto rhs = MDACCESS(sub, 1, 1);
            EXPECT_EQ(lhs, rhs);
        }
    }

    TEST(SubMdSpan, StridesWithSteps)
    {
        int data[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
        emu::mdspan m(data, 3, 4);

        EXPECT_EQ(m.rank(), 2);
        EXPECT_EQ(m.extent(0), 3);
        EXPECT_EQ(m.extent(1), 4);

        auto sub = emu::submdspan(m, emu::strided_slice{0, 3, 2}, emu::strided_slice{0, 4, 2});

        EXPECT_EQ(sub.rank(), 2);
        EXPECT_EQ(sub.extent(0), 2);
        EXPECT_EQ(sub.extent(1), 2);

        {
            auto lhs = MDACCESS(m, 0, 0);
            auto rhs = MDACCESS(sub, 0, 0);
            EXPECT_EQ(lhs, rhs);
        }
        {
            auto lhs = MDACCESS(m, 0, 2);
            auto rhs = MDACCESS(sub, 0, 1);
            EXPECT_EQ(lhs, rhs);
        }
        {
            auto lhs = MDACCESS(m, 2, 0);
            auto rhs = MDACCESS(sub, 1, 0);
            EXPECT_EQ(lhs, rhs);
        }
        {
            auto lhs = MDACCESS(m, 2, 2);
            auto rhs = MDACCESS(sub, 1, 1);
            EXPECT_EQ(lhs, rhs);
        }

    }

    TEST(SubMdSpan, KeelWholeHost)
    {
        int data[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
        emu::host::mdspan m(data, 3, 4);
        using mdspan_src = decltype(m);

        EXPECT_EQ(m.rank(), 2);
        EXPECT_EQ(m.extent(0), 3);
        EXPECT_EQ(m.extent(1), 4);

        auto sub = emu::submdspan(m);
        using mdspan_sub = decltype(sub);

        static_assert(std::same_as<typename mdspan_src::element_type, typename mdspan_sub::element_type>);
        static_assert(std::same_as<typename mdspan_src::accessor_type, typename mdspan_sub::accessor_type>);

        EXPECT_EQ(sub.rank(), 2);
        EXPECT_EQ(sub.extent(0), 3);
        EXPECT_EQ(sub.extent(1), 4);

        EXPECT_EQ(m.data_handle(), sub.data_handle());
    }

    TEST(SubMdSpan, KeelWholeHostDeductionGuide)
    {
        int data[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
        emu::host::mdspan m(data, 3, 4);
        using mdspan_src = decltype(m);

        EXPECT_EQ(m.rank(), 2);
        EXPECT_EQ(m.extent(0), 3);
        EXPECT_EQ(m.extent(1), 4);

        // rely on deduction guide but specify host mdspan
        emu::host::mdspan sub = emu::submdspan(m);
        using mdspan_sub = decltype(sub);

        static_assert(std::same_as<typename mdspan_src::element_type, typename mdspan_sub::element_type>);
        static_assert(std::same_as<typename mdspan_src::accessor_type, typename mdspan_sub::accessor_type>);

        EXPECT_EQ(sub.rank(), 2);
        EXPECT_EQ(sub.extent(0), 3);
        EXPECT_EQ(sub.extent(1), 4);

        EXPECT_EQ(m.data_handle(), sub.data_handle());
    }

    TEST(SubMdSpan, KeelWholeMdcontainer)
    {
        auto con = emu::make_mdcontainer<int>(std::array{2,3,2});

        EXPECT_EQ(con.rank(), 3);
        EXPECT_EQ(con.use_count(), 1);

        auto sub = emu::submdcontainer(con);

        EXPECT_EQ(sub.rank(), 3);
        EXPECT_EQ(con.use_count(), 2);
        EXPECT_EQ(sub.use_count(), 2);
    }

    TEST(SubMdSpan, KeelWholeMdcontainerDeductionGuide)
    {
        auto con = emu::make_mdcontainer<int>(std::array{2,3,2});

        EXPECT_EQ(con.rank(), 3);
        EXPECT_EQ(con.use_count(), 1);

        emu::mdcontainer sub = emu::submdcontainer(con);

        EXPECT_EQ(sub.rank(), 3);
        EXPECT_EQ(con.use_count(), 2);
        EXPECT_EQ(sub.use_count(), 2);
    }

    TEST(SubMdSpan, KeelWholeMdcontainerHost)
    {
        auto con = emu::host::make_mdcontainer<int>(std::array{2,3,2});

        EXPECT_EQ(con.rank(), 3);
        EXPECT_EQ(con.use_count(), 1);

        auto sub = emu::submdcontainer(con);

        static_assert(std::same_as<typename decltype(con)::element_type, typename decltype(sub)::element_type>);
        static_assert(std::same_as<typename decltype(con)::accessor_type, typename decltype(sub)::accessor_type>);

        EXPECT_EQ(sub.rank(), 3);
        EXPECT_EQ(con.use_count(), 2);
        EXPECT_EQ(sub.use_count(), 2);
    }

    TEST(SubMdSpan, MdcontainerUsingSub)
    {
        auto con = emu::make_mdcontainer<int>(std::array{2,3,2});

        EXPECT_EQ(con.rank(), 3);
        EXPECT_EQ(con.use_count(), 1);

        auto sub = emu::sub(con, 0);

        static_assert(emu::cpts::mdcontainer<decltype(sub)>);

        EXPECT_EQ(sub.rank(), 2);
        EXPECT_EQ(con.use_count(), 2);
        EXPECT_EQ(sub.use_count(), 2);
    }

    TEST(SubMdSpan, SubButShort)
    {
        auto con = emu::make_mdcontainer<int>(std::array{3,4,5,6});

        EXPECT_EQ(con.rank(), 4);
        EXPECT_EQ(con.use_count(), 1);

        emu::mdcontainer sub = emu::sub(con, 0, emu::sl(1, 3), emu::full, emu::sl(0, 6, 2));

        EXPECT_EQ(sub.rank(), 3);
        EXPECT_EQ(sub.extent(0), 2);
        EXPECT_EQ(sub.extent(1), 5);
        EXPECT_EQ(sub.extent(2), 3);

        EXPECT_EQ(con.use_count(), 2);
        EXPECT_EQ(sub.use_count(), 2);

    }

    // --- cpts::slice_argument concept ---

    TEST(SliceArgument, ConceptChecks)
    {
        static_assert( emu::cpts::slice_argument<int>);
        static_assert( emu::cpts::slice_argument<size_t>);
        static_assert( emu::cpts::slice_argument<emu::full_extent_t>);
        static_assert( emu::cpts::slice_argument<emu::strided_slice<int, int, int>>);
        static_assert( emu::cpts::slice_argument<std::pair<size_t, size_t>>);
        static_assert(!emu::cpts::slice_argument<std::string>);
    }

    // --- sl() helpers ---

    TEST(SlHelper, PairSlice)
    {
        auto s = emu::sl(2, 5);
        static_assert(std::same_as<decltype(s), std::pair<int, int>>);
        EXPECT_EQ(s.first,  2);
        EXPECT_EQ(s.second, 5);
    }

    TEST(SlHelper, StridedSlice)
    {
        auto s = emu::sl(1, 4, 2);
        static_assert(emu::cpts::detail::strided_slice<decltype(s)>);
        EXPECT_EQ(s.offset, 1);
        EXPECT_EQ(s.extent, 4);
        EXPECT_EQ(s.stride, 2);
    }

    // --- sub() dispatching to submdspan (non-owning path) ---

    TEST(Sub, MdSpanDispatch)
    {
        int data[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
        emu::mdspan m(data, 3, 4);

        auto sub = emu::sub(m, 1);

        static_assert(!emu::cpts::mdcontainer<decltype(sub)>);
        EXPECT_EQ(sub.rank(), 1);
        EXPECT_EQ(sub.extent(0), 4);
        {
            auto lhs = MDACCESS(sub, 0);
            auto rhs = MDACCESS(m, 1, 0);
            EXPECT_EQ(lhs, rhs);
        }
        {
            auto lhs = MDACCESS(sub, 3);
            auto rhs = MDACCESS(m, 1, 3);
            EXPECT_EQ(lhs, rhs);
        }
    }

    TEST(Sub, MdSpanPairSlice)
    {
        int data[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
        emu::mdspan m(data, 3, 4);

        auto sub = emu::sub(m, emu::sl(1, 3));

        EXPECT_EQ(sub.rank(), 2);
        EXPECT_EQ(sub.extent(0), 2);
        EXPECT_EQ(sub.extent(1), 4);
        {
            auto lhs = MDACCESS(sub, 0, 0);
            auto rhs = MDACCESS(m, 1, 0);
            EXPECT_EQ(lhs, rhs);
        }
        {
            auto lhs = MDACCESS(sub, 1, 0);
            auto rhs = MDACCESS(m, 2, 0);
            EXPECT_EQ(lhs, rhs);
        }
    }

    TEST(Sub, MdSpanStridedSlice)
    {
        int data[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
        emu::mdspan m(data, 3, 4);

        // every other column
        auto sub = emu::sub(m, emu::full, emu::sl(0, 4, 2));

        EXPECT_EQ(sub.rank(), 2);
        EXPECT_EQ(sub.extent(0), 3);
        EXPECT_EQ(sub.extent(1), 2);
        {
            auto lhs = MDACCESS(sub, 0, 0);
            auto rhs = MDACCESS(m, 0, 0);
            EXPECT_EQ(lhs, rhs);
        }
        {
            auto lhs = MDACCESS(sub, 0, 1);
            auto rhs = MDACCESS(m, 0, 2);
            EXPECT_EQ(lhs, rhs);
        }
        {
            auto lhs = MDACCESS(sub, 2, 1);
            auto rhs = MDACCESS(m, 2, 2);
            EXPECT_EQ(lhs, rhs);
        }
    }

    // --- submdcontainer data-correctness ---

    TEST(SubMdContainer, DataCorrectnessIndexSlice)
    {
        auto con = emu::make_mdcontainer<int>(3, 4);
        // fill with sequential values
        for (int i = 0; i < 3; ++i)
            for (int j = 0; j < 4; ++j)
                MDACCESS(con, i, j) = i * 4 + j;

        auto sub = emu::submdcontainer(con, 1);

        EXPECT_EQ(sub.rank(), 1);
        EXPECT_EQ(sub.extent(0), 4);
        for (int j = 0; j < 4; ++j) {
            auto lhs = MDACCESS(sub, j);
            auto rhs = MDACCESS(con, 1, j);
            EXPECT_EQ(lhs, rhs);
        }
    }

    TEST(SubMdContainer, DataCorrectnessPairSlice)
    {
        auto con = emu::make_mdcontainer<int>(3, 4);
        for (int i = 0; i < 3; ++i)
            for (int j = 0; j < 4; ++j)
                MDACCESS(con, i, j) = i * 4 + j;

        auto sub = emu::submdcontainer(con, emu::sl(1, 3));

        EXPECT_EQ(sub.rank(), 2);
        EXPECT_EQ(sub.extent(0), 2);
        EXPECT_EQ(sub.extent(1), 4);
        for (int i = 0; i < 2; ++i)
            for (int j = 0; j < 4; ++j) {
                auto lhs = MDACCESS(sub, i, j);
                auto rhs = MDACCESS(con, i + 1, j);
                EXPECT_EQ(lhs, rhs);
            }
    }

    TEST(SubMdContainer, DataCorrectnessStridedSlice)
    {
        auto con = emu::make_mdcontainer<int>(3, 4);
        for (int i = 0; i < 3; ++i)
            for (int j = 0; j < 4; ++j)
                MDACCESS(con, i, j) = i * 4 + j;

        // every other column
        auto sub = emu::submdcontainer(con, emu::full, emu::sl(0, 4, 2));

        EXPECT_EQ(sub.rank(), 2);
        EXPECT_EQ(sub.extent(0), 3);
        EXPECT_EQ(sub.extent(1), 2);
        for (int i = 0; i < 3; ++i) {
            {
                auto lhs = MDACCESS(sub, i, 0);
                auto rhs = MDACCESS(con, i, 0);
                EXPECT_EQ(lhs, rhs);
            }
            {
                auto lhs = MDACCESS(sub, i, 1);
                auto rhs = MDACCESS(con, i, 2);
                EXPECT_EQ(lhs, rhs);
            }
        }
    }

    // --- 3-D submdspan data-correctness ---

    TEST(SubMdSpan, ThreeDimIndexSlice)
    {
        // 2×3×4 row-major array
        int data[2 * 3 * 4];
        for (int i = 0; i < 24; ++i) data[i] = i;
        emu::mdspan m(data, 2, 3, 4);

        // fix the outermost index — result is a 3×4 view
        auto sub = emu::submdspan(m, 1);

        EXPECT_EQ(sub.rank(), 2);
        EXPECT_EQ(sub.extent(0), 3);
        EXPECT_EQ(sub.extent(1), 4);
        for (int j = 0; j < 3; ++j)
            for (int k = 0; k < 4; ++k) {
                auto lhs = MDACCESS(sub, j, k);
                auto rhs = MDACCESS(m, 1, j, k);
                EXPECT_EQ(lhs, rhs);
            }
    }

    TEST(SubMdSpan, ThreeDimMiddleIndexSlice)
    {
        int data[2 * 3 * 4];
        for (int i = 0; i < 24; ++i) data[i] = i;
        emu::mdspan m(data, 2, 3, 4);

        // fix the middle index — result is a 2×4 view
        auto sub = emu::submdspan(m, emu::full, 2);

        EXPECT_EQ(sub.rank(), 2);
        EXPECT_EQ(sub.extent(0), 2);
        EXPECT_EQ(sub.extent(1), 4);
        for (int i = 0; i < 2; ++i)
            for (int k = 0; k < 4; ++k) {
                auto lhs = MDACCESS(sub, i, k);
                auto rhs = MDACCESS(m, i, 2, k);
                EXPECT_EQ(lhs, rhs);
            }
    }

} // namespace