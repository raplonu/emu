#pragma once

#include <emu/concepts.hpp>
#include <emu/cstring_view.hpp>

#include <string>
#include <string_view>
#include <functional>

namespace emu
{
    /**
     * @brief Transparent hash functor for all standard string-like types.
     *
     * Accepts raw character pointers, `std::basic_string_view`, `emu::basic_cstring_view`,
     * and `std::basic_string`, all delegating to `std::hash<std::basic_string_view<CharT,Traits>>`.
     * The `is_transparent` member enables heterogeneous lookup in unordered associative containers
     * (e.g. `std::unordered_map` with `find("key")` without constructing a `std::string`).
     *
     * @tparam CharT   Character type (e.g. `char`, `wchar_t`).
     * @tparam Traits  Character traits type (defaults to `std::char_traits<CharT>`).
     */
    template<typename CharT, typename Traits>
    struct string_hash
    {
        using hash_type = std::hash<std::basic_string_view<CharT, Traits> >;
        using is_transparent = void;

        constexpr std::size_t operator()(const CharT* str) const noexcept { return hash_type{}(str); }
        constexpr std::size_t operator()(std::basic_string_view<CharT, Traits> str) const noexcept { return hash_type{}(str); }
        constexpr std::size_t operator()(emu::basic_cstring_view<CharT, Traits> str) const noexcept { return hash_type{}(str); }
        constexpr std::size_t operator()(const std::basic_string<CharT, Traits>& str) const noexcept { return hash_type{}(str); }
    };

    /**
     * @brief General-purpose hash functor, defaulting to `std::hash<T>`.
     *
     * Drop-in replacement for `std::hash` with a specialization for string-like types.
     *
     * @tparam T The type to hash.
     */
    template<typename T>
    struct hash : std::hash<T>
    {};

    /**
     * @brief Specialization of `emu::hash` for string view and C-string types.
     *
     * Types satisfying `cpts::any_string_view` (i.e. `std::basic_string_view` or
     * `emu::basic_cstring_view`) or `cpts::c_string` inherit from `string_hash`,
     * gaining transparent hashing across all compatible string representations.
     *
     * @tparam String A type satisfying `cpts::any_string_view` or `cpts::c_string`.
     */
    template<typename String>
        requires cpts::any_string_view<String> or cpts::c_string<String>
    struct hash<String> : string_hash<typename String::value_type, typename String::traits_type>
    {};

} // namespace emu
