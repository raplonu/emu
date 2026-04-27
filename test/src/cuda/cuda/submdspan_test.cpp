#include <gtest/gtest.h>
#include <emu/submdspan.hpp>

#include <emu/mdspan.hpp>
#include <emu/mdcontainer.hpp>
#include <emu/cuda/device/mdspan.hpp>
#include <emu/cuda/device/mdcontainer.hpp>
#include <emu/cuda/memory.hpp>
#include <emu/cuda/device.hpp>

#include <test_utility/spy.hpp>

#include <cuda/mdspan>
#include <cuda/std/mdspan>

using namespace emu_test;

namespace
{
    struct CudaSubMdSpan : public ::testing::Test {
        // Called once before all tests in this suite
        static void SetUpTestSuite() {
            ptr = emu::cuda::device::make_unique<int[]>(3 * 4);
        }

        // Called once after all tests in this suite
        static void TearDownTestSuite() {
            ptr.reset();
        }

        // Shared across all tests — must be static
        static emu::cuda::device::unique_ptr<int[]> ptr;
    };

    emu::cuda::device::unique_ptr<int[]> CudaSubMdSpan::ptr;

    TEST_F(CudaSubMdSpan, KeelWholeCudaDevice)
    {
        emu::cuda::device::mdspan m(ptr.get(), 3, 4);
        using mdspan_src = decltype(m);

        EXPECT_EQ(m.rank(), 2);
        EXPECT_EQ(m.extent(0), 3);
        EXPECT_EQ(m.extent(1), 4);

        emu::cuda::device::mdspan sub = emu::submdspan(m);
        using mdspan_sub = decltype(sub);

        static_assert(std::same_as<typename mdspan_src::element_type, typename mdspan_sub::element_type>);
        static_assert(std::same_as<typename mdspan_src::accessor_type, typename mdspan_sub::accessor_type>);

        EXPECT_EQ(sub.rank(), 2);
        EXPECT_EQ(sub.extent(0), 3);
        EXPECT_EQ(sub.extent(1), 4);

        EXPECT_EQ(m.data_handle(), sub.data_handle());
    }

    TEST_F(CudaSubMdSpan, KeelWholeCudaDeviceDeductionGuide)
    {
        emu::cuda::device::mdspan m(ptr.get(), 3, 4);
        using mdspan_src = decltype(m);

        EXPECT_EQ(m.rank(), 2);
        EXPECT_EQ(m.extent(0), 3);
        EXPECT_EQ(m.extent(1), 4);

        // rely on deduction guide
        emu::cuda::device::mdspan sub = emu::submdspan(m);
        using mdspan_sub = decltype(sub);

        static_assert(std::same_as<typename mdspan_src::element_type, typename mdspan_sub::element_type>);
        static_assert(std::same_as<typename mdspan_src::accessor_type, typename mdspan_sub::accessor_type>);

        EXPECT_EQ(sub.rank(), 2);
        EXPECT_EQ(sub.extent(0), 3);
        EXPECT_EQ(sub.extent(1), 4);

        EXPECT_EQ(m.data_handle(), sub.data_handle());
    }

    TEST_F(CudaSubMdSpan, KeelWholeCudaDeviceContainer)
    {
        spy_flag flag;
        emu::cuda::device::mdcontainer con(ptr.get(), Spy(&flag), emu::exts_flag, 3, 4);
        using mdcontainer_src = decltype(con);

        EXPECT_EQ(con.rank(), 2);
        EXPECT_EQ(con.extent(0), 3);
        EXPECT_EQ(con.extent(1), 4);

        EXPECT_EQ(con.use_count(), 1);

        emu::cuda::device::mdcontainer sub = emu::submdcontainer(con);
        using mdcontainer_sub = decltype(sub);

        static_assert(std::same_as<typename mdcontainer_src::element_type, typename mdcontainer_sub::element_type>);
        static_assert(std::same_as<typename mdcontainer_src::accessor_type, typename mdcontainer_sub::accessor_type>);

        EXPECT_EQ(sub.rank(), 2);
        EXPECT_EQ(sub.extent(0), 3);
        EXPECT_EQ(sub.extent(1), 4);

        EXPECT_EQ(con.data_handle(), sub.data_handle());

        EXPECT_EQ(con.use_count(), 2);
        EXPECT_EQ(sub.use_count(), 2);
    }

    TEST_F(CudaSubMdSpan, KeelWholeCudaDeviceContainerDeductionGuide)
    {
        spy_flag flag;
        emu::cuda::device::mdcontainer con(ptr.get(), Spy(&flag), emu::exts_flag, 3, 4);
        using mdcontainer_src = decltype(con);

        EXPECT_EQ(con.rank(), 2);
        EXPECT_EQ(con.extent(0), 3);
        EXPECT_EQ(con.extent(1), 4);

        EXPECT_EQ(con.use_count(), 1);

        // rely on deduction guide
        emu::cuda::device::mdcontainer sub = emu::submdcontainer(con);
        using mdcontainer_sub = decltype(sub);

        static_assert(std::same_as<typename mdcontainer_src::element_type, typename mdcontainer_sub::element_type>);
        static_assert(std::same_as<typename mdcontainer_src::accessor_type, typename mdcontainer_sub::accessor_type>);

        EXPECT_EQ(sub.rank(), 2);
        EXPECT_EQ(sub.extent(0), 3);
        EXPECT_EQ(sub.extent(1), 4);

        EXPECT_EQ(con.data_handle(), sub.data_handle());

        EXPECT_EQ(con.use_count(), 2);
        EXPECT_EQ(sub.use_count(), 2);
    }

} // namespace
