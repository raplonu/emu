#include <gtest/gtest.h>
#include <emu/cuda/test/device_test.hpp>

#include <emu/pybind11/cast/cuda/device.hpp>

#include <pybind11/embed.h> // everything needed for embedding

namespace py = pybind11;
namespace cu = emu::cuda;

namespace {

    EMU_CUDA_TEST(CastCudaDevice, PythonToCppRef)
    {
        try {
            auto cuda = py::module_::import("cupy").attr("cuda");

            EXPECT_THROW(py::eval("None").cast<cu::device_ref>(), py::cast_error);

            auto python_device = cuda.attr("Device")(0);

            auto cpp_device = python_device.cast<cu::device_ref>();

            EXPECT_EQ(cpp_device.get(), python_device.attr("id").cast<int>());
            EXPECT_EQ(cpp_device, ::emu::cuda::devices[0]);

        } catch (const py::error_already_set &e) {
            GTEST_SKIP() << "Could not test cupy: " << e.what();
        }
    }

    EMU_CUDA_TEST(CastCudaDevice, CppRefToPython)
    {
        try {
            auto cuda = py::module_::import("cupy").attr("cuda");

            auto device = cu::current_device();

            const pybind11::object py_device = py::cast(device);

            EXPECT_TRUE(py::isinstance(py_device, cuda.attr("Device")));
            EXPECT_EQ(py_device.attr("id").cast<int>(), device.get());

        } catch (const py::error_already_set &e) {
            GTEST_SKIP() << "Could not test cupy: " << e.what();
        }
    }

    EMU_CUDA_TEST(CastCudaDevice, NegativeDeviceId)
    {
        try {
            auto cuda = py::module_::import("cupy").attr("cuda");

            auto invalid_device = cuda.attr("Device")(-1);
            EXPECT_THROW(invalid_device.cast<cu::device_ref>(), py::cast_error);

        } catch (const py::error_already_set &e) {
            GTEST_SKIP() << "Could not test cupy: " << e.what();
        }
    }

    EMU_CUDA_TEST(CastCudaDevice, OutOfRangeDeviceId)
    {
        try {
            auto cuda = py::module_::import("cupy").attr("cuda");

            auto num_devices = static_cast<int>(cu::devices.size());
            auto invalid_device = cuda.attr("Device")(num_devices + 999);
            EXPECT_THROW(invalid_device.cast<cu::device_ref>(), py::cast_error);

        } catch (const py::error_already_set &e) {
            GTEST_SKIP() << "Could not test cupy: " << e.what();
        }
    }

} // namespace
