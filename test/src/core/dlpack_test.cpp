#include <gtest/gtest.h>

#include <emu/dlpack.hpp>
#include <emu/host/span.hpp>
#include <emu/host/mdspan.hpp>
#include <emu/type_name.hpp>

#include <complex>
#include <cstdint>

using namespace emu::dlpack;

namespace
{

    // --- data_type_code_of ---

    TEST(DLpack, DataTypeCodeSignedIntegrals)
    {
        EXPECT_EQ(emu::dlpack::data_type_code_of<int8_t>,  kDLInt);
        EXPECT_EQ(emu::dlpack::data_type_code_of<int16_t>, kDLInt);
        EXPECT_EQ(emu::dlpack::data_type_code_of<int32_t>, kDLInt);
        EXPECT_EQ(emu::dlpack::data_type_code_of<int64_t>, kDLInt);
    }

    TEST(DLpack, DataTypeCodeUnsignedIntegrals)
    {
        EXPECT_EQ(emu::dlpack::data_type_code_of<uint8_t>,  kDLUInt);
        EXPECT_EQ(emu::dlpack::data_type_code_of<uint16_t>, kDLUInt);
        EXPECT_EQ(emu::dlpack::data_type_code_of<uint32_t>, kDLUInt);
        EXPECT_EQ(emu::dlpack::data_type_code_of<uint64_t>, kDLUInt);
    }

    TEST(DLpack, DataTypeCodeFloats)
    {
        EXPECT_EQ(emu::dlpack::data_type_code_of<float>,      kDLFloat);
        EXPECT_EQ(emu::dlpack::data_type_code_of<double>,     kDLFloat);
        EXPECT_EQ(emu::dlpack::data_type_code_of<emu::half>,  kDLFloat);
    }

    TEST(DLpack, DataTypeCodeBool)
    {
        EXPECT_EQ(emu::dlpack::data_type_code_of<bool>, kDLBool);
    }

    TEST(DLpack, DataTypeCodeComplex)
    {
        EXPECT_EQ((emu::dlpack::data_type_code_of<std::complex<float>>),  kDLComplex);
        EXPECT_EQ((emu::dlpack::data_type_code_of<std::complex<double>>), kDLComplex);
    }

    struct OpaqueType {};

    TEST(DLpack, DataTypeCodeOpaqueForUnknown)
    {
        EXPECT_EQ(emu::dlpack::data_type_code_of<OpaqueType>, kDLOpaqueHandle);
    }

    // --- data_type<T> ---

    TEST(DLpack, DataTypeFloat32)
    {
        constexpr auto dt = emu::dlpack::data_type<float>;
        EXPECT_EQ(dt.code,  kDLFloat);
        EXPECT_EQ(dt.bits,  32);
        EXPECT_EQ(dt.lanes, 1);
    }

    TEST(DLpack, DataTypeInt32)
    {
        constexpr auto dt = emu::dlpack::data_type<int32_t>;
        EXPECT_EQ(dt.code,  kDLInt);
        EXPECT_EQ(dt.bits,  32);
        EXPECT_EQ(dt.lanes, 1);
    }

    TEST(DLpack, DataTypeUInt8)
    {
        constexpr auto dt = emu::dlpack::data_type<uint8_t>;
        EXPECT_EQ(dt.code,  kDLUInt);
        EXPECT_EQ(dt.bits,  8);
        EXPECT_EQ(dt.lanes, 1);
    }

    // --- data_type_ext<T> ---

    TEST(DLpack, DataTypeExtFloat64)
    {
        constexpr auto dt = emu::dlpack::data_type_ext<double>;
        EXPECT_EQ(dt.code,  kDLFloat);
        EXPECT_EQ(dt.bits,  64u);
        EXPECT_EQ(dt.lanes, 1);
    }

    TEST(DLpack, DataTypeExtMatchesDataType)
    {
        constexpr auto dt     = emu::dlpack::data_type<float>;
        constexpr auto dt_ext = emu::dlpack::data_type_ext<float>;
        EXPECT_EQ(dt.code,  dt_ext.code);
        EXPECT_EQ(dt.bits,  dt_ext.bits);
        EXPECT_EQ(dt.lanes, dt_ext.lanes);
    }

    // --- device_type_of / has_device_type ---

    TEST(DLpack, HasDeviceTypeFalseForPlainTypes)
    {
        EXPECT_FALSE(emu::dlpack::cpts::has_device_type<int>);
        EXPECT_FALSE(emu::dlpack::cpts::has_device_type<float>);
        EXPECT_FALSE(emu::dlpack::cpts::has_device_type<OpaqueType>);
    }

    TEST(DLpack, HasDeviceTypeTrueForHostMdspan)
    {
        EXPECT_TRUE(emu::dlpack::cpts::has_device_type<emu::host::mdspan_2d<float>>);
    }

    TEST(DLpack, DeviceTypeOfHostMdspan)
    {
        EXPECT_EQ(emu::dlpack::device_type_of<emu::host::mdspan_2d<float>>, kDLCPU);
    }

    TEST(DLpack, DeviceTypeOfIfSupportedReturnsValueForHostMdspan)
    {
        const auto result = emu::dlpack::device_type_of_if_supported<emu::host::mdspan_2d<float>>();
        ASSERT_TRUE(result.has_value());
        EXPECT_EQ(*result, kDLCPU);
    }

    TEST(DLpack, DeviceTypeOfIfSupportedReturnsNulloptForPlainType)
    {
        const auto result = emu::dlpack::device_type_of_if_supported<int>();
        EXPECT_FALSE(result.has_value());
    }

} // namespace
