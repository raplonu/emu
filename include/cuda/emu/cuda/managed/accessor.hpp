#pragma once

#include <cuda/mdspan>
#include <emu/detail/dlpack_types.hpp>

namespace emu::cuda
{

namespace managed
{

    template <typename Accessor>
    using accessor = ::cuda::managed_accessor<Accessor>;

} // namespace managed

namespace cpts
{

    template <typename T>
    concept managed_accessor = ::cuda::is_managed_accessor_v<T>;

    template <typename T>
    concept managed_accessible = ::cuda::is_managed_accessible_v<T>;

} // namespace cpts

namespace dlpack::spe
{

    template<typename T>
    struct device_type_of_accessor<cuda::managed::accessor<T>>
    {
        constexpr static auto value = emu::dlpack::device_type_t::kDLCUDAManaged;
    };

} // namespace dlpack::spe

} // namespace emu::cuda
