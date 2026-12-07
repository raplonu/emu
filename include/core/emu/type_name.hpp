#pragma once

#include <half.hpp>

#include <fmt/format.h>

#include <cstdint>
#include <string>
#include <typeinfo>

namespace emu
{
    //TODO: find a better place for that.
    using half_float::half;

    // Tag type used to select the fmt::format_as ADL overload for type names.
    template <typename T>
    struct type_name_t
    {};

namespace detail
{

    // Calls abi::__cxa_demangle (GCC/Clang) or equivalent to produce a human-readable name.
    std::string demangle(const char* type_name);

    std::string demangle(const std::type_info& type_info);

} // namespace detail

    // Inline variable: use as fmt argument to print the demangled name of T, e.g. fmt::format("{}", type_name<int>).
    template <typename T>
    constexpr type_name_t<T> type_name;

    // ADL customization point consumed by fmt; demangling happens here, not in the formatter.
    template<typename T>
    auto format_as(type_name_t<T>) {
        return detail::demangle(typeid(T));
    }

    // Convenience: materializes the demangled type name into a std::string.
    template <typename T>
    auto type_name_of() -> std::string {
        return fmt::to_string(type_name<T>);
    }

    // Tag type for short fixed numeric names (e.g. "int32", "float") independent of platform typedefs.
    template <typename T>
    struct numeric_name_t
    {};

    // Inline variable: use as fmt argument to print the canonical numeric name of T.
    template <typename T>
    constexpr numeric_name_t<T> numeric_name;

    // Base template left undefined; only the EMU_MAP_NUM_NAME specializations below are valid.
    template<typename T>
    auto format_as(numeric_name_t<T>);

// Specializes format_as for a single numeric type, mapping it to a fixed short name string.
#define EMU_MAP_NUM_NAME(T, name) template<> inline auto format_as<T>(numeric_name_t<T>) { return #name; }

    EMU_MAP_NUM_NAME(bool,     bool    )
    EMU_MAP_NUM_NAME(int8_t,   int8    )
    EMU_MAP_NUM_NAME(int16_t,  int16   )
    EMU_MAP_NUM_NAME(int32_t,  int32   )
    EMU_MAP_NUM_NAME(int64_t,  int64   )
    EMU_MAP_NUM_NAME(uint8_t,  uint8   )
    EMU_MAP_NUM_NAME(uint16_t, uint16  )
    EMU_MAP_NUM_NAME(uint32_t, uint32  )
    EMU_MAP_NUM_NAME(uint64_t, uint64  )
    EMU_MAP_NUM_NAME(half,     half    )
    EMU_MAP_NUM_NAME(float,    float   )
    EMU_MAP_NUM_NAME(double,   double  )

#undef EMU_MAP_NUM_NAME

} // namespace emu
