#pragma once

#include <emu/detail/basic_mdcontainer.hpp>
#include <emu/cuda/host/accessor.hpp>
#include <emu/cuda/memory.hpp>

namespace emu::cuda::host
{

    template<
        typename T, typename Extents,
        typename LayoutPolicy = layout_right,
        typename AccessorPolicy = default_accessor<T>
    >
    struct mdcontainer
        : emu::detail::basic_mdcontainer<
            T,
            Extents,
            LayoutPolicy,
            emu::cuda::host::accessor<AccessorPolicy>
        >
    {
        EMU_DELEGATE_MDCONTAINER_CONSTRUCTORS_AND_SWAP(mdcontainer, emu::detail::basic_mdcontainer, T, Extents, LayoutPolicy, emu::cuda::host::accessor<AccessorPolicy>);
    };

    EMU_DEFINE_MDCONTAINER_DEDUCTION_GUIDES(mdcontainer);

    /* Unwrapping host::accessor deduction guide */

    template< class ElementType, class Extents, class LayoutPolicy, class AccessorPolicy >
    mdcontainer( const stdex::mdspan<ElementType, Extents, LayoutPolicy, emu::cuda::host::accessor<AccessorPolicy>> & )
        -> mdcontainer<ElementType, Extents, LayoutPolicy, AccessorPolicy>;

    template< class ElementType, class Extents, class LayoutPolicy, class AccessorPolicy >
    mdcontainer( const emu::detail::basic_mdcontainer<ElementType, Extents, LayoutPolicy, emu::cuda::host::accessor<AccessorPolicy>> & )
        -> mdcontainer<ElementType, Extents, LayoutPolicy, AccessorPolicy>;

    EMU_DEFINE_MDCONTAINER_ALIAS;

    /***************************************************/
    /* factories */
    /*constructor 2 (exts)*/
    template<typename T,
             typename LayoutPolicy = layout_right,
             typename AccessorPolicy = default_accessor<T>,
             typename ...OtherIndexTypes>
    requires((std::is_convertible_v<OtherIndexTypes, size_t> && ...)
             && sizeof...(OtherIndexTypes) > 0)
    auto make_mdcontainer(OtherIndexTypes... exts){
        constexpr size_t nd = sizeof...(OtherIndexTypes);
        size_t size = (1 * ... * exts);
        auto u_ptr = emu::cuda::host::make_unique<T[]>(size);
        return mdcontainer<T, emu::dims<nd>, LayoutPolicy, AccessorPolicy>(u_ptr.get(),
            std::move(u_ptr), exts_flag, exts...);
    }

    /*constructor 3 (span<exts>)*/
    template<typename T,
             typename LayoutPolicy = layout_right,
             typename AccessorPolicy = default_accessor<T>,
             typename OtherIndexType,
             size_t N>
    mdcontainer<T, emu::dims<N>, LayoutPolicy, AccessorPolicy>
    make_mdcontainer(const emu::span<OtherIndexType, N>& exts){
        size_t size = 1;
        for(auto e : exts){ size *= e; }
        auto u_ptr = emu::cuda::host::make_unique<T[]>(size);
        return {u_ptr.get(), std::move(u_ptr), exts};
    }



    /*constructor 4 (array<exts>)*/
    template<typename T,
             typename LayoutPolicy = layout_right,
             typename AccessorPolicy = default_accessor<T>,
             typename OtherIndexType,
             size_t N>
    mdcontainer<T, emu::dims<N>, LayoutPolicy, AccessorPolicy>
    make_mdcontainer(const std::array<OtherIndexType, N>& exts){
        size_t size = 1;
        for(auto e : exts){ size *= e; }
        auto u_ptr = emu::cuda::host::make_unique<T[]>(size);
        return {u_ptr.get(), std::move(u_ptr), exts};
    }

} // namespace emu::cuda::host
