#include <emu/cuda/device.hpp>

namespace emu::cuda
{

namespace detail
{

    device_id get_current()
    {
        device_id device_id;
        EMU_CHECK_OR_THROW_WHAT(cudaGetDevice(&device_id),
                                "Failed to get current CUDA device ID");
        return device_id;
    }

    void set_current(device_id device_id)
    {
        EMU_CHECK_OR_THROW_WHAT(cudaSetDevice(device_id),
                                "Failed to set current CUDA device ID");
    }

} // namespace detail


    device_ref current_device() {
        return device_ref(detail::get_current());
    }

    void set_current(device_ref device) {
        detail::set_current(device.get());
    }

} // namespace emu::cuda
