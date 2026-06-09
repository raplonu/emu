#pragma once

#include <emu/detail/mdspan_types.hpp>
#include <emu/detail/basic_mdcontainer.hpp>

#include <utility>

namespace emu
{

namespace cpts
{

namespace detail
{

    /// An integer-like type that, when used as a slice specifier, collapses a dimension to a single element.
    template<typename T>
    concept index_type = std::is_convertible_v<T, size_t>;

    /// Matches `full_extent_t` — selects the entire extent of a dimension without reducing rank.
    template<typename T>
    concept full_extent = std::same_as<T, full_extent_t>;

    /// Matches `emu::strided_slice` — selects elements starting at an offset, for a given count, with a step.
    template<typename T>
    concept strided_slice = specialization_of<T, emu::strided_slice>;

    /// A `std::pair<A, B>` where both members are convertible to `size_t`, selecting the half-open range [first, second).
    template<typename T>
    concept pair_of_size = specialization_of<T, std::pair>
                       and std::is_convertible_v<typename T::first_type, size_t>
                       and std::is_convertible_v<typename T::second_type, size_t>;

} // namespace detail

    /**
     * @brief Concept satisfied by any valid slice specifier for `emu::sub` / `emu::submdspan`.
     *
     * A slice specifier is one of:
     *  - an integer index   — collapses the dimension, reducing rank by 1
     *  - `full_extent_t`    — keeps the entire dimension as-is
     *  - `strided_slice`    — picks elements with an offset, count, and step
     *  - `std::pair<A, B>`  — selects the half-open range [first, second)
     */
    template<typename T>
    concept slice_argument = detail::index_type<T> or detail::full_extent<T> or detail::strided_slice<T> or detail::pair_of_size<T>;

} // namespace cpts

    /// Convenience constant for `full_extent_t{}` — pass as a slice to keep the entire extent of a dimension.
    inline constexpr full_extent_t full = full_extent_t{};

    /**
     * @brief Create a half-open range slice `[a, b)` for use with `emu::sub` / `emu::submdspan`.
     *
     * Equivalent to `std::pair{a, b}`.
     */
    constexpr auto sl(auto a, auto b) {
        return std::pair{a, b};
    }

    /**
     * @brief Create a strided slice for use with `emu::sub` / `emu::submdspan`.
     *
     * @param offset  First element index.
     * @param ext     Number of elements to select.
     * @param stride  Step between successive elements.
     */
    constexpr auto sl(auto offset, auto ext, auto stride) {
        return strided_slice{offset, ext, stride};
    }

    /**
     * @brief Extract a sub-view from a `stdex::mdspan`, automatically filling trailing dimensions with `full_extent`.
     *
     * Unlike `stdex::submdspan`, callers may omit trailing slice specifiers; omitted dimensions are kept whole.
     * The return type preserves the concrete `MdSpan` template (e.g. `emu::host::mdspan` in → `emu::host::mdspan` out).
     *
     * @tparam SliceSpecifiers  Zero or more slice specifiers (at most `Extents::rank()` of them).
     * @param  src    Source mdspan.
     * @param  slices Slice specifiers for the leading dimensions.
     * @return A new mdspan of the same concrete type covering the requested sub-region (non-owning view).
     */
    template<
        typename T,
        typename Extents,
        typename LayoutPolicy,
        typename AccessorPolicy,
        class... SliceSpecifiers
    >
    constexpr auto submdspan(
        const stdex::mdspan<T, Extents, LayoutPolicy, AccessorPolicy> &src, SliceSpecifiers... slices)
    {
        return [&]<std::size_t... Is>(std::index_sequence<Is...>) {
            return stdex::submdspan(src, slices..., ((void)Is, full_extent)...);
        } (std::make_index_sequence<Extents::rank() - sizeof...(SliceSpecifiers)>{});
    }

    /**
     * @brief Extract a sub-view from a `basic_mdcontainer`, sharing ownership with the source via its capsule.
     *
     * The returned container holds the same capsule as `src`, so the underlying allocation stays alive as long as
     * either the source or any sub-container exists.  Trailing dimensions not covered by `slices` are kept whole.
     *
     * @tparam SliceSpecifiers  Zero or more slice specifiers (at most `Extents::rank()` of them).
     * @param  src    Source mdcontainer.
     * @param  slices Slice specifiers for the leading dimensions.
     * @return A new `basic_mdcontainer` sharing ownership and covering the requested sub-region.
     */
    template<
    typename T,
        typename Extents,
        typename LayoutPolicy,
        typename AccessorPolicy,
        class... SliceSpecifiers
    >
    constexpr auto submdcontainer(
        const detail::basic_mdcontainer<T, Extents, LayoutPolicy, AccessorPolicy> &src, SliceSpecifiers... slices)
    {
        auto res = emu::submdspan(src, EMU_FWD(slices)...);

        using new_extents_type = typename decltype(res)::extents_type;

        return detail::basic_mdcontainer(
            res.data_handle(),
            src.capsule(),
            res.mapping(),
            src.accessor()
        );
    }

    /**
     * @brief Unified slicing entry point for any mdspan or mdcontainer type.
     *
     * Dispatches to `emu::submdcontainer` when `MdType` satisfies `cpts::mdcontainer`, otherwise to
     * `emu::submdspan`.  Trailing dimensions not covered by `slices` are kept whole.
     *
     * Static assertions provide clear error messages when the number of slice specifiers exceeds the rank or
     * when an argument does not satisfy `cpts::slice_argument`.
     *
     * @tparam MdType           A type satisfying `cpts::mdspan` or `cpts::mdcontainer`.
     * @tparam SliceSpecifiers  Zero or more `cpts::slice_argument` values.
     * @param  src    Source span or container.
     * @param  slices Slice specifiers.
     * @return Sub-view (or sub-container sharing ownership) covering the requested region.
     */
    template<
        typename MdType,
        class... SliceSpecifiers
    >
    constexpr auto sub(
        const MdType &src, SliceSpecifiers... slices)
    {

        if constexpr (
            sizeof...(SliceSpecifiers) <= MdType::rank()
            and (cpts::slice_argument<SliceSpecifiers> and ...)
        ) {

            if constexpr (cpts::mdcontainer<MdType>) {
                return emu::submdcontainer(src, EMU_FWD(slices)...);
            } else {
                return emu::submdspan(src, EMU_FWD(slices)...);
            }
        } else {
            static_assert(sizeof...(SliceSpecifiers) <= MdType::rank(), "Too many slice specifiers for the rank of the mdspan");
            static_assert((cpts::slice_argument<SliceSpecifiers> and ...), "All slice specifiers must be either an index, a full_extent, a strided_slice or a pair of size");
        }
    }

} // namespace emu
