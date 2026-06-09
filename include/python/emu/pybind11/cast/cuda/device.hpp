#pragma once

#include <emu/cuda.hpp>
#include <emu/optional.hpp>
#include <emu/macro.hpp>

#include <emu/pybind11/format.hpp>

#include <pybind11/pybind11.h>
#include <pybind11/cast.h>

namespace emu::pybind11::detail
{

    inline optional<emu::cuda::device_ref> device_ref_from_handle(::pybind11::handle src) {
        if (src.is_none()) {
            return nullopt;
        }

        auto type = ::pybind11::type::handle_of(src);
        auto module_path = fmt::to_string(type.attr("__module__"));
        if (module_path == "cupy.cuda.device")
        {
            auto qualified_name = fmt::to_string(type.attr("__qualname__"));
            if (qualified_name == "Device") {
                auto id = src.attr("id").cast<int>();
                if (id < 0 || static_cast<std::size_t>(id) >= ::emu::cuda::devices.size()) {
                    return nullopt;
                }
                return ::emu::cuda::devices[static_cast<std::size_t>(id)];
            }
        }

        return nullopt;
    }

    inline ::pybind11::handle device_ref_to_handle(::emu::cuda::device_ref value) {
        auto cuda = ::pybind11::module_::import("cupy").attr("cuda");
        return cuda.attr("Device")(value.get()).inc_ref();
    }

} // namespace emu::pybind11::detail


PYBIND11_NAMESPACE_BEGIN(PYBIND11_NAMESPACE)

namespace detail
{

    template<>
    struct type_caster< ::emu::cuda::device_ref >
    {
        constexpr type_caster() noexcept
            : value(0)
        {}

        PYBIND11_TYPE_CASTER(::emu::cuda::device_ref, const_name("cuda::device"));

        bool load(handle src, bool /* convert */) {
            value = EMU_UNWRAP_OR_RETURN_FALSE(emu::pybind11::detail::device_ref_from_handle(src));
            return true;
        }

        static pybind11::handle cast(const ::emu::cuda::device_ref& value, pybind11::return_value_policy /* policy */, pybind11::handle) {
            return emu::pybind11::detail::device_ref_to_handle(value);
        }
    };
} // namespace detail

PYBIND11_NAMESPACE_END(PYBIND11_NAMESPACE)
