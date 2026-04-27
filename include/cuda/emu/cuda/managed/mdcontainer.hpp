#pragma once

#include <emu/detail/basic_mdcontainer.hpp>
#include <emu/cuda/managed/accessor.hpp>

namespace emu::cuda::managed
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
            managed::accessor<AccessorPolicy>
        >
    {
        EMU_DELEGATE_MDCONTAINER_CONSTRUCTORS_AND_SWAP(mdcontainer, emu::detail::basic_mdcontainer, T, Extents, LayoutPolicy, managed::accessor<AccessorPolicy>);
    };

    EMU_DEFINE_MDCONTAINER_DEDUCTION_GUIDES(mdcontainer);

    /* Unwrapping managed::accessor deduction guide */

    template< class ElementType, class Extents, class LayoutPolicy, class AccessorPolicy >
    mdcontainer( const stdex::mdspan<ElementType, Extents, LayoutPolicy, managed::accessor<AccessorPolicy>> & )
        -> mdcontainer<ElementType, Extents, LayoutPolicy, AccessorPolicy>;

    template< class ElementType, class Extents, class LayoutPolicy, class AccessorPolicy >
    mdcontainer( const emu::detail::basic_mdcontainer<ElementType, Extents, LayoutPolicy, managed::accessor<AccessorPolicy>> & )
        -> mdcontainer<ElementType, Extents, LayoutPolicy, AccessorPolicy>;

    EMU_DEFINE_MDCONTAINER_ALIAS;

} // namespace emu::cuda::managed
