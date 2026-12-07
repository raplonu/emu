#pragma once

#include <emu/type_traits.hpp>
#include <emu/concepts.hpp>
#include <emu/assert.hpp>

#include <emu/detail/basic_mdspan.hpp>
#include <emu/capsule.hpp>

#include <tuple>

namespace emu
{

namespace detail
{

    template<typename T, typename Extents, typename LayoutPolicy, typename AccessorPolicy>
    struct basic_mdcontainer;

} // namespace detail

namespace cpts
{

    template <typename T>
    concept mdcontainer
        = std::derived_from<
            rm_cvref<T>,
            emu::detail::basic_mdcontainer<
                typename rm_cvref<T>::element_type,
                typename rm_cvref<T>::extents_type,
                typename rm_cvref<T>::layout_type,
                typename rm_cvref<T>::accessor_type
            >
        >;

    template <typename T>
    concept const_mdcontainer = mdspan<T> and std::is_const_v<typename rm_cvref<T>::element_type>;

    template <typename T>
    concept mutable_mdcontainer = mdspan<T> and (not std::is_const_v<typename rm_cvref<T>::element_type>);

} // namespace detail

namespace detail
{
    struct exts_flag_t {};

    template<typename T, typename Extents, typename LayoutPolicy, typename AccessorPolicy>
    struct basic_mdcontainer : stdex::mdspan<T, Extents, LayoutPolicy, AccessorPolicy>, emu::capsule
    {
        using mdspan_type = stdex::mdspan<T, Extents, LayoutPolicy, AccessorPolicy>;
        using capsule_base = emu::capsule;

        using extents_type     = typename mdspan_type::extents_type;
        using layout_type      = typename mdspan_type::layout_type;
        using accessor_type    = typename mdspan_type::accessor_type;
        using mapping_type     = typename mdspan_type::mapping_type;
        using element_type     = typename mdspan_type::element_type;
        using value_type       = typename mdspan_type::value_type;
        using index_type       = typename mdspan_type::index_type;
        using size_type        = typename mdspan_type::size_type;
        using rank_type        = typename mdspan_type::rank_type;
        using data_handle_type = typename mdspan_type::data_handle_type;
        using reference        = typename mdspan_type::reference;

        using mdspan_type::mdspan_type;

        // ###########################################
        // # Default constructor
        // ###########################################

        constexpr basic_mdcontainer() = default;

    private:
        // #################################################
        // # Constructors from `capsule_from_range` result #
        // #################################################

        /// Views the range designated by `source` as a rank 1 mdspan of the size of the range.
        template< typename Range >
        constexpr explicit basic_mdcontainer( std::tuple<emu::capsule, Range*>&& source )
            : mdspan_type( std::ranges::data(*std::get<1>(source)), std::ranges::size(*std::get<1>(source)) )
            , capsule_base( std::move(std::get<0>(source)) )
        {}

        /// Views the range designated by `source` with the shape given by `args`.
        /// When `check_size` is true, asserts that the range and the mdspan have the same size.
        template< typename Range, typename... Args >
        constexpr basic_mdcontainer( std::tuple<emu::capsule, Range*>&& source, bool check_size, Args&&... args )
            : mdspan_type( std::ranges::data(*std::get<1>(source)), EMU_FWD(args)... )
            , capsule_base( std::move(std::get<0>(source)) )
        {
            if (check_size) check_range_size(*std::get<1>(source));
        }

    public:
        // ##########################################
        // # Sized range constructor (non standard) #
        // ##########################################

        template< cpts::contiguous_sized_range Range >
            requires (mdspan_type::rank() == 1)
                 and (std::ranges::borrowed_range<Range> or cpts::relocatable_owning_range<Range>)
        constexpr explicit basic_mdcontainer( Range&& r )
            : basic_mdcontainer( capsule_from_range(EMU_FWD(r)) )
        {}


        // ##################################
        // # Variadic shape constructor (2) #
        // ##################################

        template< std::ranges::contiguous_range Range, typename... OtherIndexTypes >
            requires (std::convertible_to<OtherIndexTypes, size_type> and ...)
                 and (std::is_nothrow_convertible_v<OtherIndexTypes, size_type> and ...)
                 and (sizeof...(OtherIndexTypes) == mdspan_type::rank_dynamic() or sizeof...(OtherIndexTypes) == mdspan_type::rank())
        constexpr explicit basic_mdcontainer( Range&& r, OtherIndexTypes... exts )
            : basic_mdcontainer( capsule_from_range(EMU_FWD(r)), /* check_size = */ false, exts... )
        {}

        //TODO: check if this constructor is viable.
        // The main issue comes from the distinction with the constructor above.
        // The only way to distinct these two is to be able to check if the DataHolder is convertible to size_type or not.
        template< std::ranges::contiguous_range Range, typename DataHolder, typename... OtherIndexTypes >
            requires (std::convertible_to<OtherIndexTypes, size_type> and ...)
                 and (std::is_nothrow_convertible_v<OtherIndexTypes, size_type> and ...)
                 and (sizeof...(OtherIndexTypes) == mdspan_type::rank_dynamic() or sizeof...(OtherIndexTypes) == mdspan_type::rank())
                // and (not std::convertible_to<DataHolder, size_type>)
        constexpr explicit basic_mdcontainer( Range&& r, DataHolder&& dh, exts_flag_t, OtherIndexTypes... exts )
            : mdspan_type( std::ranges::data(r), exts... )
            , capsule_base(EMU_FWD(dh))
        {}

        //TODO: same issue here
        template< typename DataHolder, typename... OtherIndexTypes >
            requires (std::convertible_to<OtherIndexTypes, size_type> and ...)
                and (std::is_nothrow_convertible_v<OtherIndexTypes, size_type> and ...)
                and (sizeof...(OtherIndexTypes) == mdspan_type::rank_dynamic() or sizeof...(OtherIndexTypes) == mdspan_type::rank())
                // and (not std::convertible_to<DataHolder, size_type>)
        constexpr explicit basic_mdcontainer( data_handle_type p, DataHolder&& dh, exts_flag_t, OtherIndexTypes... exts )
            : mdspan_type( p, exts... )
            , capsule_base(EMU_FWD(dh))
        {}


        // ##############################
        // # Span shape constructor (3) #
        // ##############################

        template< std::ranges::contiguous_range Range, typename OtherIndexType, std::size_t N >
            requires std::convertible_to<OtherIndexType, size_type>
                 and std::is_nothrow_convertible_v<OtherIndexType, size_type>
                 and ((N == mdspan_type::rank()) || (N == mdspan_type::rank_dynamic()))
        constexpr explicit(N != mdspan_type::rank_dynamic())
        basic_mdcontainer( Range&& r, std::span<OtherIndexType, N> exts )
            : basic_mdcontainer( capsule_from_range(EMU_FWD(r)), /* check_size = */ false, exts )
        {}

        template< std::ranges::contiguous_range Range, typename DataHolder, typename OtherIndexType, std::size_t N >
            requires std::convertible_to<OtherIndexType, size_type>
                 and std::is_nothrow_convertible_v<OtherIndexType, size_type>
                 and ((N == mdspan_type::rank()) || (N == mdspan_type::rank_dynamic()))
        constexpr explicit(N != mdspan_type::rank_dynamic())
        basic_mdcontainer( Range&& r, DataHolder&& dh, std::span<OtherIndexType, N> exts )
            : mdspan_type( std::ranges::data(r), exts )
            , capsule_base(EMU_FWD(dh))
        {}

        template< typename DataHolder, typename OtherIndexType, std::size_t N >
            requires std::convertible_to<OtherIndexType, size_type>
                 and std::is_nothrow_convertible_v<OtherIndexType, size_type>
                 and ((N == mdspan_type::rank()) || (N == mdspan_type::rank_dynamic()))
        constexpr explicit(N != mdspan_type::rank_dynamic())
        basic_mdcontainer( data_handle_type p, DataHolder&& dh, std::span<OtherIndexType, N> exts )
            : mdspan_type( p, exts )
            , capsule_base(EMU_FWD(dh))
        {}


        // ###############################
        // # Array shape constructor (4) #
        // ###############################

        template< std::ranges::contiguous_range Range, typename OtherIndexType, std::size_t N >
        constexpr explicit(N != mdspan_type::rank_dynamic())
        basic_mdcontainer( Range&& r, const std::array<OtherIndexType, N>& exts )
            : basic_mdcontainer( capsule_from_range(EMU_FWD(r)), /* check_size = */ false, exts )
        {}

        template< std::ranges::contiguous_range Range, typename DataHolder, typename OtherIndexType, std::size_t N >
        constexpr explicit(N != mdspan_type::rank_dynamic())
        basic_mdcontainer( Range&& r, DataHolder&& dh, const std::array<OtherIndexType, N>& exts )
            : mdspan_type( std::ranges::data(r), exts )
            , capsule_base(EMU_FWD(dh))
        {}

        template< typename DataHolder, typename OtherIndexType, std::size_t N >
        constexpr explicit(N != mdspan_type::rank_dynamic())
        basic_mdcontainer( data_handle_type p, DataHolder&& dh, const std::array<OtherIndexType, N>& exts )
            : mdspan_type( p, exts )
            , capsule_base(EMU_FWD(dh))
        {}


        // ##########################
        // # extent constructor (5) #
        // ##########################

        template< std::ranges::contiguous_range Range >
        basic_mdcontainer( Range&& r, const extents_type& exts )
            : basic_mdcontainer( capsule_from_range(EMU_FWD(r)), /* check_size = */ true, exts )
        {}

        template< std::ranges::contiguous_range Range, typename DataHolder >
        basic_mdcontainer( Range&& r, DataHolder&& dh, const extents_type& exts )
            : mdspan_type( std::ranges::data(r), exts )
            , capsule_base(EMU_FWD(dh))
        {
            check_range_size(r);
        }

        template< typename DataHolder >
        basic_mdcontainer( data_handle_type p, DataHolder&& dh, const extents_type& exts )
            : mdspan_type( p, exts )
            , capsule_base(EMU_FWD(dh))
        {}


        // ###########################
        // # mapping constructor (6) #
        // ###########################

        template< std::ranges::contiguous_range Range >
        basic_mdcontainer( Range&& r, const mapping_type& m )
            : basic_mdcontainer( capsule_from_range(EMU_FWD(r)), /* check_size = */ true, m )
        {}

        template< std::ranges::contiguous_range Range, typename DataHolder >
        basic_mdcontainer( Range&& r, DataHolder&& dh, const mapping_type& m )
            : mdspan_type( std::ranges::data(r), m )
            , capsule_base(EMU_FWD(dh))
        {
            check_range_size(r);
        }

        template< typename DataHolder >
        basic_mdcontainer( data_handle_type p, DataHolder&& dh, const mapping_type& m )
            : mdspan_type( p, m )
            , capsule_base(EMU_FWD(dh))
        {}


        // ########################################
        // # mapping and accessor constructor (7) #
        // ########################################

        template< std::ranges::contiguous_range Range >
        basic_mdcontainer( Range&& r, const mapping_type& m, const accessor_type& a )
            : basic_mdcontainer( capsule_from_range(EMU_FWD(r)), /* check_size = */ true, m, a )
        {}

        template< std::ranges::contiguous_range Range, typename DataHolder >
        basic_mdcontainer( Range&& r, DataHolder&& dh, const mapping_type& m, const accessor_type& a )
            : mdspan_type( std::ranges::data(r), m, a )
            , capsule_base(EMU_FWD(dh))
        {
            check_range_size(r);
        }

        template< typename DataHolder >
        basic_mdcontainer( data_handle_type p, DataHolder&& dh, const mapping_type& m, const accessor_type& a )
            : mdspan_type( p, m, a )
            , capsule_base(EMU_FWD(dh))
        {}



        // ################################
        // # other mdspan constructor (8) #
        // ################################

        //TODO: check if allow OActualType to be different to actual_type is a good idea.
        template< typename OtherElementType, typename OtherExtents,
                  typename OtherLayoutPolicy, typename OtherAccessor,
                  typename OMapping = typename OtherLayoutPolicy::template mapping<OtherExtents> >
        constexpr explicit(
            not std::is_convertible_v<
                const OMapping&,
                mapping_type
            >
         or not std::is_convertible_v<const OtherAccessor&, accessor_type>
        )
        basic_mdcontainer( const basic_mdcontainer<OtherElementType, OtherExtents,
                             OtherLayoutPolicy, OtherAccessor>& other )
            : mdspan_type(other.data_handle(), other.mapping(), other.accessor())
            , capsule_base(other.capsule())
        {}

        template< typename OtherElementType, typename OtherExtents,
                  typename OtherLayoutPolicy, typename OtherAccessor,
                  typename OMapping = typename OtherLayoutPolicy::template mapping<OtherExtents> >
        constexpr explicit(
            not std::is_convertible_v<
                const OMapping&,
                mapping_type
            >
            or not std::is_convertible_v<const OtherAccessor&, accessor_type>
        )
        basic_mdcontainer( const stdex::mdspan<OtherElementType, OtherExtents,
                             OtherLayoutPolicy, OtherAccessor>& other )
            : mdspan_type( other )
            , capsule_base()
        {}

        template< typename OtherElementType, typename OtherExtents,
                  typename OtherLayoutPolicy, typename OtherAccessor,
                  typename DataHolder,
                  typename OMapping = typename OtherLayoutPolicy::template mapping<OtherExtents> >
        constexpr explicit(
            not std::is_convertible_v<
                const OMapping&,
                mapping_type
            >
            or not std::is_convertible_v<const OtherAccessor&, accessor_type>
        )
        basic_mdcontainer( const stdex::mdspan<OtherElementType, OtherExtents,
                             OtherLayoutPolicy, OtherAccessor>& other,
                      DataHolder&& dh )
            : mdspan_type( other )
            , capsule_base(EMU_FWD(dh))
        {}

        constexpr basic_mdcontainer( const basic_mdcontainer& rhs ) = default;
        constexpr basic_mdcontainer( basic_mdcontainer&& rhs ) = default;

        constexpr basic_mdcontainer& operator=(const basic_mdcontainer&) = default;
        constexpr basic_mdcontainer& operator=(basic_mdcontainer&&) = default;

        constexpr ~basic_mdcontainer() = default;

        emu::capsule&        capsule() &      noexcept { return static_cast<emu::capsule&>(*this); }
        emu::capsule const & capsule() const& noexcept { return static_cast<const emu::capsule&>(*this); }
        emu::capsule         capsule() &&     noexcept { return static_cast<emu::capsule>(*this); }

        template<typename Range>
        constexpr void check_range_size( [[maybe_unused]] Range&& r ) const
        {
            if constexpr (std::ranges::sized_range<Range>) {
                EMU_ASSERT_MSG( std::ranges::size(r) == mdspan_type::size(), "input range and mdspan size mismatch" );
            }
        }

    };

    template< class MappingType, class AccessorType >
    basic_mdcontainer( const typename AccessorType::data_handle_type&, const MappingType&,
            const AccessorType& )
        -> basic_mdcontainer<typename AccessorType::element_type,
                    typename MappingType::extents_type,
                    typename MappingType::layout_type, AccessorType>;

    template< class MappingType, class DataHolder, class AccessorType >
    basic_mdcontainer( const typename AccessorType::data_handle_type&, DataHolder&&,
            const MappingType&, const AccessorType& )
        -> basic_mdcontainer<typename AccessorType::element_type,
                    typename MappingType::extents_type,
                    typename MappingType::layout_type, AccessorType>;


} // namespace detail

    constexpr detail::exts_flag_t exts_flag;

    template<
        template<typename, typename, typename, typename> class MdContainer,
        typename T,
        typename Extents,
        typename LayoutPolicy,
        typename AccessorPolicy,
        class... SliceSpecifiers
    >
    constexpr auto submdcontainer(
        const MdContainer<T, Extents, LayoutPolicy, AccessorPolicy> &src, SliceSpecifiers... slices)
    {
        using mdspan_type = typename MdContainer<T, Extents, LayoutPolicy, AccessorPolicy>::mdspan_type;

        auto res = emu::submdspan(static_cast<mdspan_type>(src), EMU_FWD(slices)...);

        using new_extents_type = typename decltype(res)::extents_type;
        using new_layout_type = typename decltype(res)::layout_type;

        return MdContainer<T, new_extents_type, new_layout_type, AccessorPolicy>(
            res.data_handle(),
            src.capsule(),
            res.mapping(),
            src.accessor()
        );
    }

} // namespace emu

#define EMU_DEFINE_MDCONTAINER_DEDUCTION_GUIDES(mdcontainer_type)                                                   \
    /* ############################################## */                                                            \
    /* # Sized range deduction guide (non standard) # */                                                            \
    /* ############################################## */                                                            \
                                                                                                 \
    template< emu::cpts::contiguous_sized_range Range >                                                             \
        requires (not std::is_array_v<Range>)                                                                       \
    mdcontainer_type( Range&& )                                                                                     \
        -> mdcontainer_type< rm_ref< std::ranges::range_reference_t< rm_ref<Range> > >,                             \
                    extents<std::size_t, 1>>;                                                                       \
                                                                                                 \
    /* #################################### */                                                                      \
    /* # Static array deduction guide (1) # */                                                                      \
    /* #################################### */                                                                      \
                                                                                                 \
    template< class CArray >                                                                                        \
        requires(std::is_array_v<CArray> && std::rank_v<CArray> == 1)                                               \
    mdcontainer_type( CArray& )                                                                                     \
        -> mdcontainer_type< std::remove_all_extents_t<CArray>,                                                     \
                    extents<std::size_t, std::extent_v<CArray, 0>>>;                                                \
                                                                                                 \
    /* ############################### */                                                                           \
    /* # pointer deduction guide (2) # */                                                                           \
    /* ############################### */                                                                           \
                                                                                                 \
    template< class Pointer >                                                                                       \
        requires(std::is_pointer_v<std::remove_reference_t<Pointer>>)                                               \
    mdcontainer_type( Pointer&& )                                                                                   \
        -> mdcontainer_type< std::remove_pointer_t<std::remove_reference_t<Pointer>>,                               \
                    extents<size_t>>;                                                                               \
                                                                                                 \
    /* ###################################### */                                                                    \
    /* # variadic shape deduction guide (3) # */                                                                    \
    /* ###################################### */                                                                    \
                                                                                                 \
    template< class ElementType, class... Integrals >                                                               \
        requires((std::is_convertible_v<Integrals, std::size_t> && ...) and                                         \
                    sizeof...(Integrals) > 0)                                                                       \
    explicit mdcontainer_type( ElementType*, Integrals... )                                                         \
        -> mdcontainer_type<ElementType, dextents<std::size_t, sizeof...(Integrals)>>;                              \
                                                                                                 \
    template< std::ranges::contiguous_range Range, class... Integrals >                                             \
        requires((std::is_convertible_v<Integrals, std::size_t> && ...) and                                         \
                    sizeof...(Integrals) > 0)                                                                       \
    explicit mdcontainer_type( Range&&, Integrals... )                                                              \
        -> mdcontainer_type<range_cv_value<Range>, dextents<std::size_t, sizeof...(Integrals)>>;                    \
                                                                                                                    \
    template< class ElementType, class DataHolder, class... Integrals >                                             \
        requires((std::is_convertible_v<Integrals, std::size_t> && ...) and                                         \
                    sizeof...(Integrals) > 0)                                                                       \
    explicit mdcontainer_type( ElementType*, DataHolder&&, emu::detail::exts_flag_t, Integrals... )                 \
        -> mdcontainer_type<ElementType, dextents<std::size_t, sizeof...(Integrals)>>;                              \
                                                                                                                    \
    template< std::ranges::contiguous_range Range, class DataHolder, class... Integrals >                           \
        requires((std::is_convertible_v<Integrals, std::size_t> && ...) and                                         \
                    sizeof...(Integrals) > 0)                                                                       \
    explicit mdcontainer_type( Range&&, DataHolder&&, emu::detail::exts_flag_t, Integrals... )                      \
        -> mdcontainer_type<range_cv_value<Range>, dextents<std::size_t, sizeof...(Integrals)>>;                    \
                                                                                                 \
    /* ############################ */                                                                              \
    /* # span deduction guide (4) # */                                                                              \
    /* ############################ */                                                                              \
                                                                                                 \
    template< class ElementType, class OtherIndexType, std::size_t N >                                              \
    mdcontainer_type( ElementType*, std::span<OtherIndexType, N> )                                                  \
        -> mdcontainer_type<ElementType, dextents<std::size_t, N>>;                                                 \
                                                                                                 \
    template< std::ranges::contiguous_range Range, class OtherIndexType, std::size_t N >                            \
    mdcontainer_type( Range&&, std::span<OtherIndexType, N> )                                                       \
        -> mdcontainer_type<range_cv_value<Range>, dextents<std::size_t, N>>;                                       \
                                                                                                 \
    /* ############################# */                                                                             \
    /* # array deduction guide (5) # */                                                                             \
    /* ############################# */                                                                             \
                                                                                                 \
    template< class ElementType, class OtherIndexType, std::size_t N >                                              \
    mdcontainer_type( ElementType*, const std::array<OtherIndexType, N>& )                                          \
        -> mdcontainer_type<ElementType, dextents<std::size_t, N>>;                                                 \
                                                                                                 \
    template< std::ranges::contiguous_range Range, class OtherIndexType, std::size_t N >                            \
    mdcontainer_type( Range&&, const std::array<OtherIndexType, N>& )                                               \
        -> mdcontainer_type<range_cv_value<Range>, dextents<std::size_t, N>>;                                       \
                                                                                                 \
    /* ############################## */                                                                            \
    /* # extent deduction guide (6) # */                                                                            \
    /* ############################## */                                                                            \
                                                                                                 \
    template< class ElementType, class IndexType, std::size_t... ExtentsPack >                                      \
    mdcontainer_type( ElementType*, const extents<IndexType, ExtentsPack...>& )                                     \
        -> mdcontainer_type<ElementType, extents<IndexType, ExtentsPack...>>;                                       \
                                                                                                 \
    template< std::ranges::contiguous_range Range, class IndexType, std::size_t... ExtentsPack >                    \
    mdcontainer_type( Range&&, const extents<IndexType, ExtentsPack...>& )                                          \
        -> mdcontainer_type<range_cv_value<Range>, extents<IndexType, ExtentsPack...>>;                             \
                                                                                                 \
    /* ############################### */                                                                           \
    /* # mapping deduction guide (7) # */                                                                           \
    /* ############################### */                                                                           \
                                                                                                 \
    template< class ElementType, class MappingType >                                                                \
    mdcontainer_type( ElementType*, const MappingType& )                                                            \
        -> mdcontainer_type<ElementType, typename MappingType::extents_type,                                        \
                    typename MappingType::layout_type>;                                                             \
                                                                                                 \
    template< std::ranges::contiguous_range Range, class MappingType >                                              \
    mdcontainer_type( Range&&, const MappingType& )                                                                 \
        -> mdcontainer_type<range_cv_value<Range>, typename MappingType::extents_type,                              \
                    typename MappingType::layout_type>;                                                             \
                                                                                                 \
    /* ############################################ */                                                              \
    /* # mapping and accessor deduction guide (8) # */                                                              \
    /* ############################################ */                                                              \
                                                                                                 \
    template< class MappingType, class AccessorType >                                                               \
    mdcontainer_type( const typename AccessorType::data_handle_type&, const MappingType&,                           \
            const AccessorType& )                                                                                   \
        -> mdcontainer_type<typename AccessorType::element_type,                                                    \
                    typename MappingType::extents_type,                                                             \
                    typename MappingType::layout_type, AccessorType>;                                               \
                                                                                                 \
    template< class MappingType, class DataHolder, class AccessorType >                                             \
    mdcontainer_type( const typename AccessorType::data_handle_type&, DataHolder&&,                                 \
            const MappingType&, const AccessorType& )                                                               \
        -> mdcontainer_type<typename AccessorType::element_type,                                                    \
                    typename MappingType::extents_type,                                                             \
                    typename MappingType::layout_type, AccessorType>;                                               \
                                                                                                                    \
    template< std::ranges::contiguous_range Range, class MappingType, class AccessorType >                          \
    mdcontainer_type( Range&&, const MappingType&,                                                                  \
            const AccessorType& )                                                                                   \
        -> mdcontainer_type<range_cv_value<Range>,                                                                  \
                    typename MappingType::extents_type,                                                             \
                    typename MappingType::layout_type, AccessorType>;                                               \
                                                                                                                    \
    /* ############################################ */                                                              \
    /* # base mdspan deduction guide (8)          # */                                                              \
    /* ############################################ */                                                              \
    template< class ElementType, class Extents, class LayoutPolicy, class AccessorPolicy >                          \
    mdcontainer_type( const emu::stdex::mdspan<ElementType, Extents, LayoutPolicy, AccessorPolicy> & )              \
        -> mdcontainer_type<ElementType, Extents, LayoutPolicy, AccessorPolicy>;                                    \
                                                                                                                    \
        template< class ElementType, class Extents, class LayoutPolicy, class AccessorPolicy >                      \
    mdcontainer_type( const emu::detail::basic_mdcontainer<ElementType, Extents, LayoutPolicy, AccessorPolicy> & )  \
        -> mdcontainer_type<ElementType, Extents, LayoutPolicy, AccessorPolicy>



#define EMU_DELEGATE_MDCONTAINER_CONSTRUCTORS_AND_SWAP(mdcontainer_type, base_type, ...)                                            \
    using base = base_type<__VA_ARGS__>;                                                                                            \
    using base::base;                                                                                                               \
    constexpr mdcontainer_type() noexcept(::std::is_nothrow_default_constructible_v<base>) = default;                               \
    template<typename OtherElementType, typename OtherExtents, typename OtherLayoutPolicy, typename OtherAccessor>                  \
    requires ::std::convertible_to<const typename OtherLayoutPolicy::template mapping<OtherExtents>&, typename base::mapping_type>  \
          && ::std::convertible_to<const OtherAccessor&, typename base::accessor_type>                                              \
    constexpr mdcontainer_type(const base_type<OtherElementType, OtherExtents, OtherLayoutPolicy, OtherAccessor>& other) noexcept   \
        : base(other.data_handle(), other.capsule(), other.mapping(), other.accessor())                                             \
    {}                                                                                                                              \
    template<typename OtherElementType, typename OtherExtents, typename OtherLayoutPolicy, typename OtherAccessor>                  \
    requires ::std::convertible_to<const typename OtherLayoutPolicy::template mapping<OtherExtents>&, typename base::mapping_type>  \
          && ::std::convertible_to<const OtherAccessor&, typename base::accessor_type>                                              \
    constexpr mdcontainer_type(base_type<OtherElementType, OtherExtents, OtherLayoutPolicy, OtherAccessor>&& other) noexcept        \
        : base(other.data_handle(), std::move(other.capsule()), other.mapping(), other.accessor())                                  \
    {}                                                                                                                              \
    friend constexpr void swap(mdcontainer_type& x, mdcontainer_type& y) noexcept {                                                 \
        swap(static_cast<base&>(x), static_cast<base&>(y));                                                                         \
        swap(static_cast<emu::capsule&>(x), static_cast<emu::capsule&>(y));                                                         \
    }


    // template< class ElementType, class MappingType, class AccessorType >
    // mdcontainer_type( const typename AccessorType::data_handle_type&, const MappingType&,
    //         const AccessorType& )
    //     -> mdcontainer_type<typename AccessorType::element_type,
    //                 typename MappingType::extents_type,
    //                 typename MappingType::layout_type, AccessorType>;

    //     template< typename OtherElementType, typename OtherExtents,
    //               typename OtherLayoutPolicy, typename OtherAccessor,
    //               typename OMapping = typename OtherLayoutPolicy::template mapping<OtherExtents> >
    //     constexpr explicit(
    //         not std::is_convertible_v<
    //             const OMapping&,
    //             mapping_type
    //         >
    //      or not std::is_convertible_v<const OtherAccessor&, accessor_type>
    //     )
    //     basic_mdcontainer( const basic_mdcontainer<OtherElementType, OtherExtents,
    //                          OtherLayoutPolicy, OtherAccessor>& other )
    //         : mdspan_type(static_cast<const mdspan_type&>(other))
    //         , capsule_base(other.capsule())
    //     {}

    //     template< typename OtherElementType, typename OtherExtents,
    //               typename OtherLayoutPolicy, typename OtherAccessor,
    //               typename DataHolder,
    //               typename OMapping = typename OtherLayoutPolicy::template mapping<OtherExtents> >
    //     constexpr explicit(
    //         not std::is_convertible_v<
    //             const OMapping&,
    //             mapping_type
    //         >
    //         or not std::is_convertible_v<const OtherAccessor&, accessor_type>
    //     )
    //     basic_mdcontainer( const stdex::mdspan<OtherElementType, OtherExtents,
    //                          OtherLayoutPolicy, OtherAccessor>& other,
    //                   DataHolder&& dh )
    //         : mdspan_type( other )
    //         , capsule_base(EMU_FWD(dh))
    //     {}

#define EMU_DEFINE_MDCONTAINER_ALIAS                                                                 \
template<typename ElementType> using mdcontainer_0d   = mdcontainer<ElementType, d0>;                \
                                                                                                     \
template<typename ElementType> using mdcontainer_1d   = mdcontainer<ElementType, d1>;                \
template<typename ElementType> using mdcontainer_2d   = mdcontainer<ElementType, d2>;                \
template<typename ElementType> using mdcontainer_3d   = mdcontainer<ElementType, d3>;                \
                                                                                                     \
template<typename ElementType> using mdcontainer_1d_c = mdcontainer<ElementType, d1>;                \
template<typename ElementType> using mdcontainer_2d_c = mdcontainer<ElementType, d2>;                \
template<typename ElementType> using mdcontainer_3d_c = mdcontainer<ElementType, d3>;                \
                                                                                                     \
template<typename ElementType> using mdcontainer_1d_f = mdcontainer<ElementType, d1, layout_f>;      \
template<typename ElementType> using mdcontainer_2d_f = mdcontainer<ElementType, d2, layout_f>;      \
template<typename ElementType> using mdcontainer_3d_f = mdcontainer<ElementType, d3, layout_f>;      \
                                                                                                     \
template<typename ElementType> using mdcontainer_1d_s = mdcontainer<ElementType, d1, layout_stride>; \
template<typename ElementType> using mdcontainer_2d_s = mdcontainer<ElementType, d2, layout_stride>; \
template<typename ElementType> using mdcontainer_3d_s = mdcontainer<ElementType, d3, layout_stride>
