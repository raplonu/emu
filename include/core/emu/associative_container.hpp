#pragma once

#include <emu/hash.hpp>

#include <map>
#include <set>

#include <unordered_map>
#include <unordered_set>

namespace emu
{

    /**
     * @brief `std::map` with a transparent comparator by default.
     *
     * Differs from `std::map` only in that the default `Compare` is `std::less<>` instead
     * of `std::less<Key>`. `std::less<>` defines `is_transparent`, enabling heterogeneous
     * lookup: e.g. calling `find` with a `const char*` on a `map<std::string_view, T>`
     * without constructing a temporary key object.
     *
     * @tparam Key       Key type.
     * @tparam T         Mapped type.
     * @tparam Compare   Comparator — defaults to `std::less<>` (transparent).
     * @tparam Allocator Allocator type.
     */
    template<
        class Key,
        class T,
        class Compare = std::less<>,
        class Allocator = std::allocator<std::pair<const Key, T>>
    >
    using map = std::map<Key, T, Compare, Allocator>;

    /**
     * @brief `std::unordered_map` with transparent hash and equality by default.
     *
     * Uses `emu::hash<Key>` (which inherits `is_transparent` for string-like key types)
     * and `std::equal_to<>` (always transparent). For string-like keys such as
     * `std::string_view` or `emu::cstring_view`, both the hash and the equality
     * comparator are transparent, enabling heterogeneous lookup in C++20:
     * e.g. `find` with a `const char*` without allocating a key object.
     *
     * @tparam Key       Key type.
     * @tparam T         Mapped type.
     * @tparam Hash      Hash functor — defaults to `emu::hash<Key>`.
     * @tparam KeyEqual  Equality functor — defaults to `std::equal_to<>` (transparent).
     * @tparam Allocator Allocator type.
     */
    template<
        class Key,
        class T,
        class Hash = ::emu::hash<Key>,
        class KeyEqual = std::equal_to<>,
        class Allocator = std::allocator< std::pair<const Key, T> >
    >
    using unordered_map = std::unordered_map<Key, T, Hash, KeyEqual, Allocator>;

    /**
     * @brief `std::set` with a transparent comparator by default.
     *
     * Differs from `std::set` only in that the default `Compare` is `std::less<>` instead
     * of `std::less<Key>`, enabling heterogeneous lookup out of the box.
     *
     * @tparam Key       Key type.
     * @tparam Compare   Comparator — defaults to `std::less<>` (transparent).
     * @tparam Allocator Allocator type.
     */
    template<
        class Key,
        class Compare = std::less<>,
        class Allocator = std::allocator<Key>
    >
    using set = std::set<Key, Compare, Allocator>;

    /**
     * @brief `std::unordered_set` with `emu::hash<Key>` as the default hash.
     *
     * Uses `emu::hash<Key>` for hashing, but the default equality comparator is
     * `std::equal_to<Key>` (not transparent). Unlike `emu::unordered_map`, heterogeneous
     * lookup is therefore not available by default even for string-like key types.
     * To enable it, pass `std::equal_to<>` explicitly as the `KeyEqual` template argument.
     *
     * @tparam Key       Key type.
     * @tparam Hash      Hash functor — defaults to `emu::hash<Key>`.
     * @tparam KeyEqual  Equality functor — defaults to `std::equal_to<Key>` (not transparent).
     * @tparam Allocator Allocator type.
     */
    template<
        class Key,
        class Hash = emu::hash<Key>,
        class KeyEqual = std::equal_to<Key>,
        class Allocator = std::allocator<Key>
    >
    using unordered_set = std::unordered_set<Key, Hash, KeyEqual, Allocator>;


} // namespace emu
