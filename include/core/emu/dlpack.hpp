#pragma once

#include <emu/detail/dlpack_types.hpp>
#include <emu/optional.hpp>

#include <cstdint>
#include <half.hpp>
#include <complex>

namespace emu::dlpack
{

namespace spe
{

    template<typename T>
    struct device_type_of {
        constexpr static bool unsupported = true;
    };

    template<cpts::has_accessor T>
    struct device_type_of<T> : device_type_of_accessor<typename T::accessor_type> {};

} // namespace spe

namespace cpts
{

    template<typename T>
    concept has_device_type = not requires { spe::device_type_of<T>::unsupported; };

} // namespace cpts

    template<typename T>
    constexpr inline auto device_type_of = spe::device_type_of<T>::value;

    template<typename T>
    constexpr inline optional<device_type_t> device_type_of_if_supported()
    {
        if constexpr (cpts::has_device_type<T>)
            return device_type_of<T>;
        else
            return nullopt;
    }

    template<typename T>
    inline constexpr uint8_t data_type_code_of = data_type_code_t::kDLOpaqueHandle; // default to opaque handle for unknown types.

    template<std::signed_integral T>
    inline constexpr uint8_t data_type_code_of<T> = data_type_code_t::kDLInt;

    template<std::unsigned_integral T>
    inline constexpr uint8_t data_type_code_of<T> = data_type_code_t::kDLUInt;

    template<std::floating_point T>
    inline constexpr uint8_t data_type_code_of<T> = data_type_code_t::kDLFloat;

    template<>
    inline constexpr uint8_t data_type_code_of<half> = data_type_code_t::kDLFloat;

    template<>
    inline constexpr uint8_t data_type_code_of<bool> = data_type_code_t::kDLBool;

    template<typename T>
    inline constexpr uint8_t data_type_code_of<std::complex<T>> = data_type_code_t::kDLComplex;

    //TODO: Stay in sync with dlpack supported types.

    template<typename T>
    constexpr dlpack::data_type_t data_type{.code = data_type_code_of<T>, .bits = sizeof(T) * CHAR_BIT, .lanes = 1};

    template<typename T>
    constexpr dlpack::data_type_ext_t data_type_ext{.code = data_type_code_of<T>, .bits = sizeof(T) * CHAR_BIT, .lanes = 1};

} // namespace emu::dlpack
