#pragma once

#include <cuda/mdspan>

namespace emu::cuda
{

namespace host
{

    template <typename Accessor>
    using accessor = ::cuda::host_accessor<Accessor>;

} // namespace host

namespace cpts
{

    template <typename T>
    concept host_accessor = ::cuda::is_host_accessor_v<T>;

    template <typename T>
    concept host_accessible = ::cuda::is_host_accessible_v<T>;

} // namespace cpts

} // namespace emu::cuda
