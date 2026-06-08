#include <gtest/gtest.h>

#include <emu/cuda/device/mdcontainer.hpp>
#include <emu/cuda/device.hpp>
#include <emu/span.hpp>

#include <array>

namespace
{
    namespace cu = emu::cuda;

    template<typename C, typename A, std::size_t N>
    void check(C& con, std::size_t expected_size, const std::array<A, N>& dims) {
        EXPECT_EQ(con.size(), expected_size);
        EXPECT_EQ(con.rank(), N);
        EXPECT_EQ(con.use_count(), 1);
        EXPECT_NE(con.data_handle(), nullptr);

        for (std::size_t i = 0; i < N; ++i) {
            EXPECT_EQ(con.extents().extent(i), dims[i]);
        }
    }

    template<typename T, std::size_t... Exts>
    void test_make_from_array() {
        auto dims = std::array{Exts...};
        constexpr std::size_t size = (1 * ... * Exts);

        auto con = cu::device::make_mdcontainer<T>(dims);

        check(con, size, dims);
    }

    template<typename T, std::size_t... Exts>
    void test_make_from_span() {
        auto dims = std::array{Exts...};
        constexpr std::size_t size = (1 * ... * Exts);

        const emu::span sdims = dims;
        auto con = cu::device::make_mdcontainer<T>(sdims);

        check(con, size, dims);
    }

    template<typename T, std::size_t... Exts>
    void test_make_from_device_and_array() {
        auto dims = std::array{Exts...};
        constexpr std::size_t size = (1 * ... * Exts);

        auto con = cu::device::make_mdcontainer<T>(cu::current_device(), dims);

        check(con, size, dims);
    }

    TEST(CudaDeviceMdContainer, MakeFromArrayOfExtents)
    {
        test_make_from_array<int, 2>();
        test_make_from_array<int, 2, 3>();
        test_make_from_array<int, 2, 3, 2>();
    }

    TEST(CudaDeviceMdContainer, MakeFromSpanOfExtents)
    {
        test_make_from_span<int, 2>();
        test_make_from_span<int, 2, 3>();
        test_make_from_span<int, 2, 3, 2>();
    }

    TEST(CudaDeviceMdContainer, MakeFromDeviceAndArrayOfExtents)
    {
        test_make_from_device_and_array<int, 2>();
        test_make_from_device_and_array<int, 2, 3>();
        test_make_from_device_and_array<int, 2, 3, 2>();
    }

} // namespace
