#pragma once

#include <emu/detail/dlpack_types.hpp>
#include <emu/detail/mdspan_types.hpp>
#include <emu/optional.hpp>
#include <emu/type_name.hpp>

#include <cstdint>
#include <complex>

namespace emu::dlpack
{

namespace spe
{

    /**
     * @brief Primary template — marks `T` as having no associated DLPack device type.
     *
     * The presence of `unsupported` is detected by the `cpts::has_device_type` concept.
     * Specialise (or inherit from `device_type_of_accessor`) to provide a `value`.
     */
    template<typename T>
    struct device_type_of {
        constexpr static bool unsupported = true;
    };

    /// @brief Derives the device type from `T`'s accessor when `T` satisfies `cpts::has_accessor`.
    template<cpts::has_accessor T>
    struct device_type_of<T> : device_type_of_accessor<typename T::accessor_type> {};

    /// @brief The standard `default_accessor` dereferences a raw pointer on the host,
    /// so any mdspan built on it maps to the CPU device.
    template<typename ElementType>
    struct device_type_of_accessor<::emu::default_accessor<ElementType>> {
        constexpr static auto value = device_type_t::kDLCPU;
    };

} // namespace spe

namespace cpts
{

    /// @brief Satisfied when `spe::device_type_of<T>` provides a `value` (i.e. `unsupported` is absent).
    template<typename T>
    concept has_device_type = not requires { spe::device_type_of<T>::unsupported; };

} // namespace cpts

    /// @brief The DLPack `device_type_t` associated with `T`; requires `cpts::has_device_type<T>`.
    template<typename T>
    constexpr inline auto device_type_of = spe::device_type_of<T>::value;

    /**
     * @brief Returns the DLPack device type for `T`, or `nullopt` when `T` has no known device mapping.
     */
    template<typename T>
    constexpr inline optional<device_type_t> device_type_of_if_supported()
    {
        if constexpr (cpts::has_device_type<T>)
            return device_type_of<T>;
        else
            return nullopt;
    }

    //TODO: Stay in sync with dlpack supported types.

    /// @brief Maps `T` to its DLPack data-type code; defaults to `kDLOpaqueHandle` for unrecognised types.
    template<typename T>
    inline constexpr uint8_t data_type_code_of = data_type_code_t::kDLOpaqueHandle;

    /// @brief Signed integer types map to `kDLInt`.
    template<std::signed_integral T>
    inline constexpr uint8_t data_type_code_of<T> = data_type_code_t::kDLInt;

    /// @brief Unsigned integer types map to `kDLUInt`.
    template<std::unsigned_integral T>
    inline constexpr uint8_t data_type_code_of<T> = data_type_code_t::kDLUInt;

    /// @brief Standard floating-point types map to `kDLFloat`.
    template<std::floating_point T>
    inline constexpr uint8_t data_type_code_of<T> = data_type_code_t::kDLFloat;

    /// @brief `half` maps to `kDLFloat` (16-bit IEEE float).
    template<>
    inline constexpr uint8_t data_type_code_of<half> = data_type_code_t::kDLFloat;

    /// @brief `bool` maps to `kDLBool`.
    template<>
    inline constexpr uint8_t data_type_code_of<bool> = data_type_code_t::kDLBool;

    /// @brief `std::complex<T>` maps to `kDLComplex`.
    template<typename T>
    inline constexpr uint8_t data_type_code_of<std::complex<T>> = data_type_code_t::kDLComplex;

    /**
     * @brief A `DLDataType` descriptor for scalar type `T` (single lane, bit-width derived from `sizeof(T)`).
     */
    template<typename T>
    constexpr dlpack::data_type_t data_type{.code = data_type_code_of<T>, .bits = sizeof(T) * CHAR_BIT, .lanes = 1};

    /**
     * @brief A `DLDataTypeExt` descriptor for scalar type `T` (single lane, bit-width derived from `sizeof(T)`).
     *
     * Prefer this over `data_type` when the element size may exceed 255 bits.
     */
    template<typename T>
    constexpr dlpack::data_type_ext_t data_type_ext{.code = data_type_code_of<T>, .bits = sizeof(T) * CHAR_BIT, .lanes = 1};

} // namespace emu::dlpack
