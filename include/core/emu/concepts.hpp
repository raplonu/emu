#pragma once

#include <emu/type_traits.hpp>

#include <fmt/core.h>

#include <concepts>
#include <ranges>
#include <type_traits>
#include <array>
#include <ranges>

namespace emu
{

namespace cpts
{

    // #################
    // # misc concepts #
    // #################

    using std::same_as;
    using std::convertible_to;

    template <typename T1, typename T2>
    concept not_same_as = not same_as<T1, T2>;

    template <typename T1, typename T2>
    concept equivalent = same_as<decay<T1>, decay<T2>>;

    template <typename T1, typename T2>
    concept not_equivalent = not equivalent<T1, T2>;

    template <class T, template <class...> class Template>
    concept specialization_of = is_specialization<T, Template>;

    template <typename Derived, typename Base>
    concept not_derived_from = not std::derived_from<Derived, Base>;

    template <typename T>
    concept ref = is_ref<T>;

    template <typename T>
    concept lref = is_lref<T>;

    template<typename T>
    concept rref = is_rref<T>;

    template <typename T>
    concept not_ref = not is_ref<T>;

    template <typename T>
    concept not_lref = not is_lref<T>;

    template<typename T>
    concept not_rref = not is_rref<T>;

    template<typename T>
    concept pointer = std::is_pointer_v<T>;

    template<typename T>
    concept truthy = convertible_to<T, bool>;

    template <typename T>
    concept array = std::is_array_v<T>;

    // #########################
    // # utility type concepts #
    // #########################


    // ############
    // # std view #
    // ############



    // ############
    // # emu view #
    // ############

    //TODO: using derived_from allow container to be considered to be a span.
    // Which is true, but may not be what we want.


    // #################
    // # span concepts #
    // #################

    // cannot use is_specialization here because second span argument is not a type.

    // ######################
    // # container concepts #
    // ######################


    // ###################
    // # mdspan concepts #
    // ###################

    // ########################
    // # mdcontainer concepts #
    // ########################


    // #################
    // # view concepts #
    // #################

    // template <typename T>
    // concept view = span<T> or mdspan<T>;

    // template <typename T>
    // concept const_view = const_span<T> or const_mdspan<T>;

    // template <typename T>
    // concept mutable_view = mutable_span<T> or mutable_mdspan<T>;

    // ####################
    // # capsule concetps #
    // ####################


    // ###################
    // # layout concepts #
    // ###################

    template <typename T>
    concept contiguous_sized_range = std::ranges::contiguous_range<T>
                                  and std::ranges::sized_range<T>;



namespace detail
{

    template <typename T>
    struct is_std_array : std::false_type {};

    template <typename T, std::size_t N>
    struct is_std_array<std::array<T, N>> : std::true_type {};

} // namespace detail

    template <typename T>
    concept std_array = detail::is_std_array<decay<T>>::value;

    /**
     * @brief Concept that models a range a capsule can take ownership of.
     *
     * Satisfied when `T` is not a `std::array` and is either:
     * - a non-const rvalue that is not a borrowed view, which is moved into the capsule, or
     * - a type that opted in through `spe::enable_relocatable_owning_range`, which is moved or
     *   copied into the capsule.
     *
     * A const rvalue is excluded because it can only be copied.
     *
     * Examples:
     * Satisfied by: `std::vector<int>`, `std::string`
     * Not satisfied by: `std::vector<int>&`, `const std::vector<int>`, `std::span<int>`,
     * `std::array<int, 3>`, `int[3]`
     *
     * @tparam T
     */
    template <typename T>
    concept relocatable_owning_range = std::ranges::range<T>
        and (  spe::enable_relocatable_owning_range<rm_cvref<T>>
            or (    not is_lref<T> and not is_const<rm_ref<T>>
                and not (std::ranges::view<rm_cvref<T>> and std::ranges::borrowed_range<T>)))
        and std::constructible_from<rm_cvref<T>, T>
        and not std_array<T>;

    template <typename T>
    concept formattable = requires (const T& v, fmt::format_context ctx) {
        fmt::formatter<T>().format(v, ctx);
    };

    template <typename P>
    concept const_pointer = std::is_pointer_v<P> and std::is_const_v<std::remove_pointer_t<P>>;

    template <typename R>
    concept c_string = requires(const R r) {
        { r.c_str() } -> const_pointer; // Can't know for sure if it's a char type.
        { r.size() } -> std::convertible_to<std::size_t>;
    };

} // namespace cpts


// namespace host::cpts
// {

//     template <typename T>
//     concept span = std::derived_from<T, host::span<
//                     typename T::element_type, T::extent>>;

//     template <typename T>
//     concept container = std::derived_from<T, host::container<
//                     typename T::element_type, T::extent>>;

//     template <typename T>
//     concept mdspan = emu::cpts::specialization_of<T, host::mdspan>;

//     template <typename T>
//     concept mdcontainer = emu::cpts::specialization_of<T, host::mdcontainer>;

// } // namespace host::cpts

// namespace cuda::device::cpts
// {

//     template <typename T>
//     concept span = std::derived_from<T, cuda::device::span<
//                     typename T::element_type, T::extent>>;

//     template <typename T>
//     concept container = std::derived_from<T, cuda::device::container<
//                     typename T::element_type, T::extent>>;

//     template <typename T>
//     concept mdspan = emu::cpts::specialization_of<T, cuda::device::mdspan>;

//     template <typename T>
//     concept mdcontainer = emu::cpts::specialization_of<T, cuda::device::mdcontainer>;

// } // namespace cuda::device::cpts

// namespace cpts
// {

//     template<typename T>
//     concept any_span = span<T> or host::cpts::span<T> or cuda::device::cpts::span<T>;

//     template<typename T>
//     concept any_container = container<T> or host::cpts::container<T> or cuda::device::cpts::container<T>;

//     template<typename T>
//     concept any_mdspan = mdspan<T> or host::cpts::mdspan<T> or cuda::device::cpts::mdspan<T>;

//     template<typename T>
//     concept any_mdcontainer = mdcontainer<T> or host::cpts::mdcontainer<T> or cuda::device::cpts::mdcontainer<T>;

//     template<typename T>
//     concept any_view = any_span<T> or any_mdspan<T>;

//     template<typename T>
//     concept any_owning = any_container<T> or any_mdcontainer<T>;

// } // namespace cpts

} // namespace emu
