#pragma once

#include <cuda/mdspan>
#include <emu/dlpack.hpp>

namespace emu
{

namespace cuda
{

namespace device
{

    template <typename Accessor>
    using accessor = ::cuda::device_accessor<Accessor>;

} // namespace device


namespace cpts
{

    template <typename T>
    concept device_accessor = ::cuda::is_device_accessor_v<T>;

    template <typename T>
    concept device_accessible = ::cuda::is_device_accessible_v<T>;

} // namespace cpts

} // namespace cuda

namespace dlpack::spe
{

        template<typename T>
        struct device_type_of_accessor<cuda::device::accessor<T>>
        {
            constexpr static auto value = emu::dlpack::device_type_t::kDLCUDA;
        };

} // namespace dlpack::spe

} // namespace emu
