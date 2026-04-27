#pragma once

#include <emu/detail/basic_mdspan.hpp>
#include <emu/cuda/managed/accessor.hpp>

namespace emu::cuda::managed
{

    template<
        typename T, typename Extents,
        typename LayoutPolicy = layout_right,
        typename AccessorPolicy = default_accessor<T>
    >
    struct mdspan : stdex::mdspan<T, Extents, LayoutPolicy, managed::accessor<AccessorPolicy>>
    {
        EMU_DELEGATE_MDSPAN_CONSTRUCTORS_AND_SWAP(mdspan, stdex::mdspan, T, Extents, LayoutPolicy, managed::accessor<AccessorPolicy>);
    };

    EMU_DEFINE_MDSPAN_DEDUCTION_GUIDES(mdspan);

    /* Unwrapping managed::accessor deduction guide */
    template< class ElementType, class Extents, class LayoutPolicy, class AccessorPolicy >
    mdspan( const stdex::mdspan<ElementType, Extents, LayoutPolicy, managed::accessor<AccessorPolicy>> & )
        -> mdspan<ElementType, Extents, LayoutPolicy, AccessorPolicy>;

    EMU_DEFINE_MDSPAN_ALIAS;

} // namespace emu::cuda::managed
