#pragma once

#include <emu/capsule.hpp>
#include <pybind11/pytypes.h>

namespace emu
{

    inline pybind11::capsule to_py_capsule(capsule&& cap) {
        // `cap.release()` will remove the ownership of `cap` thus transfering it to the returned `pybind11::capsule`.
        return pybind11::capsule(cap.release(), [](void* ptr) {
            auto* cap = static_cast<capsule::interface*>(ptr);
            emu::capsule::manual_release(cap);
        });
    }

    inline pybind11::capsule to_py_capsule(const capsule& cap) {
        auto* ptr = cap.holder;
        // `capsule::manual_hold` will increase the reference count of the held object, thus ensuring the validity of
        // the pointer until the returned `pybind11::capsule` is destructed.
        emu::capsule::manual_hold(ptr);
        return pybind11::capsule(cap.holder, [](void* ptr) {
            auto* cap = static_cast<capsule::interface*>(ptr);
            emu::capsule::manual_release(cap);
        });
    }

} // namespace emu