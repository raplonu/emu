#pragma once

#include <emu/cuda/error.hpp>

#include <cuda/devices>

namespace emu::cuda
{
    using ::cuda::device_ref;
    using ::cuda::devices;

    using device_id = int;

namespace detail
{

    device_id get_current();

    void set_current(device_id device_id);

} // namespace detail


    device_ref current_device();

    void set_current(device_ref device);

    template<typename Fn>
    auto set_current_and_invoke(device_ref device, Fn&& fn) -> decltype(fn()) {
        set_current(device);
        return EMU_FWD(fn)();
    }

} // namespace emu::cuda

#define EMU_CUDA_SET_DEVICE_AND_ASSIGN(DEVICE_REF, VALUE) \
    ::emu::cuda::set_current_and_invoke(DEVICE_REF, [&] { return VALUE; })
