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

    template<typename T>
    concept index_type = std::is_convertible_v<T, size_t>;

    template<typename T>
    concept full_extent = std::same_as<T, full_extent_t>;

    template<typename T>
    concept strided_slice = specialization_of<T, emu::strided_slice>;

    template<typename T>
    concept pair_of_size = specialization_of<T, std::pair>
                       and std::is_convertible_v<typename T::first_type, size_t>
                       and std::is_convertible_v<typename T::second_type, size_t>;

} // namespace detail

    template<typename T>
    concept slice_argument = detail::index_type<T> or detail::full_extent<T> or detail::strided_slice<T> or detail::pair_of_size<T>;

} // namespace cpts

    inline constexpr full_extent_t full = full_extent_t{};

    constexpr auto sl(auto a, auto b) {
        return std::pair{a, b};
    }

    constexpr auto sl(auto offset, auto ext, auto stride) {
        return strided_slice{offset, ext, stride};
    }

    /**
     * @brief Select a submdspan from a mdspan. It return the template same type as the input mdspan.
     *
     * Contrary to stdex::submdspan this function does not requires to provide the full_extent for the non selected dimensions.
     *
     * @tparam SliceSpecifiers
     * @param src
     * @param slices
     * @return sub MdSpan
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
