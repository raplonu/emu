.. _arrays:

Arrays
======

The array subsystem is the central component of **emu**.  It provides a
uniform, policy-based family of 1-D and N-D array types that cover host
memory, CUDA device memory, and CUDA unified (managed) memory, all sharing
a common interface.

Design overview
---------------

The hierarchy is built around two CRTP bases:

* ``emu::detail::basic_span`` — extends ``std::span`` and adds a customizable
  accessor policy and CRTP helpers so that slicing operations return the
  concrete derived type.
* ``emu::detail::basic_mdcontainer`` — extends ``std::mdspan`` and adds
  ``emu::capsule``-based lifetime management.

Four concrete 1-D types and their N-D counterparts are derived from these
bases:

.. list-table::
   :header-rows: 1
   :widths: 35 65

   * - Type
     - Description
   * - :cpp:class:`emu::span\<T, Extent, Accessor\>`
     - Non-owning, 1-D contiguous view.  Like ``std::span`` with a
       customizable accessor and CRTP slicing.
   * - :cpp:class:`emu::container\<T, Extent, Accessor\>`
     - Owning 1-D array.  Combines ``emu::span`` with ``emu::capsule``
       for lifetime management.
   * - ``emu::mdspan\<T, Extents, Layout, Accessor\>``
     - Alias for ``std::mdspan``; convenience dimension aliases are
       provided by ``EMU_DEFINE_MDSPAN_ALIAS``.
   * - :cpp:class:`emu::mdcontainer\<T, Extents, Layout, Accessor\>`
     - Owning N-D array.  Combines ``std::mdspan`` semantics with
       ``emu::capsule`` lifetime management.

Dimension aliases
-----------------

``EMU_DEFINE_MDSPAN_ALIAS`` and ``EMU_DEFINE_MDCONTAINER_ALIAS`` create
short aliases for the most common combinations:

.. code-block:: cpp

   emu::mdspan_2d<float>      // 2-D, row-major (C order)
   emu::mdspan_2d_f<float>    // 2-D, column-major (Fortran order)
   emu::mdspan_2d_s<float>    // 2-D, strided

   emu::mdcontainer_2d<float> // owning 2-D row-major

The suffix ``_Xd`` stands for X dimensions; ``_c`` is row-major (default),
``_f`` is column-major, ``_s`` is strided.

Lifecycle and ownership
-----------------------

**Non-owning (span / mdspan)**

Spans carry a *pointer* and a *size* (or extents) but no ownership.  They
are cheap to copy and can be freely sliced:

.. code-block:: cpp

   float buf[64];
   emu::span<float> s(buf, 64);
   auto first_32 = s.first(32);   // still emu::span<float>

**Owning (container / mdcontainer)**

Containers additionally hold an ``emu::capsule`` that keeps the backing
allocation alive via atomic reference counting.  Ownership is transferred
by move; copy is shallow (the capsule reference count is bumped):

.. code-block:: cpp

   auto v = emu::make_container<float>(256);  // heap allocation

   // Pass to a function that only needs a view
   void process(emu::span<float>);
   process(v);   // implicit conversion: container → span

   // Move into another container
   auto w = std::move(v);   // v is now empty

Factory functions
-----------------

.. code-block:: cpp

   // 1-D
   auto v = emu::make_container<float>(n);

   // N-D — variadic extents (most common)
   auto m = emu::make_mdcontainer<float>(rows, cols);

   // N-D — from std::array of extents
   auto a = emu::make_mdcontainer<float>(std::array{rows, cols});

   // N-D — from a pre-built mapping (preserves strides)
   auto s = emu::make_mdcontainer<float>(my_mapping);

Memory flavors
--------------

Each concrete type is available in four memory flavors:

.. list-table::
   :header-rows: 1
   :widths: 30 30 40

   * - Header
     - Namespace
     - Memory location
   * - ``emu/span.hpp``
     - ``emu``
     - Host, generic accessor
   * - ``emu/host/span.hpp``
     - ``emu`` (host accessor)
     - Host, with explicit host-accessor policy
   * - ``emu/cuda/device/span.hpp``
     - ``emu::cuda::device``
     - CUDA device memory
   * - ``emu/cuda/managed/span.hpp``
     - ``emu::cuda::managed``
     - CUDA unified (managed) memory

The same pattern applies to ``container``, ``mdspan``, and ``mdcontainer``.

CUDA examples
~~~~~~~~~~~~~

.. code-block:: cpp

   #include <emu/cuda/device/container.hpp>
   #include <emu/cuda/managed/mdcontainer.hpp>

   // Device-only allocation on the current device
   auto d = emu::cuda::device::make_container<float>(1024);

   // Unified memory — accessible from both host and device
   auto m = emu::cuda::managed::make_mdcontainer<float>(64, 64);

Byte-level utilities
--------------------

The free functions ``as_bytes``, ``as_writable_bytes``, ``as_auto_bytes``,
and ``as_t`` operate on any span type and preserve the concrete span type
of their argument:

.. code-block:: cpp

   emu::span<float> s = ...;
   auto bytes = emu::as_bytes(s);              // span<const byte>
   auto wb    = emu::as_writable_bytes(s);     // span<byte>
   auto fp16  = emu::as_t<half>(as_bytes(s));  // span<half> (reinterpret)

Python integration
------------------

Include the appropriate pybind11 caster header and ``emu`` array types are
automatically usable as function parameters and return types in Python
bindings:

.. code-block:: cpp

   #include <emu/pybind11/cast/mdspan.hpp>   // mdspan ↔ NumPy array
   #include <emu/pybind11/cast/span.hpp>     // span   ↔ NumPy array

   PYBIND11_MODULE(mymodule, m) {
       m.def("fill", [](emu::mdcontainer_2d<float> out, float value) {
           for (std::size_t i = 0; i < out.extent(0); ++i)
               for (std::size_t j = 0; j < out.extent(1); ++j)
                   out(i, j) = value;
       });
   }

The casters handle both C (row-major) and Fortran (column-major) NumPy
arrays and expose layout information via ``emu``'s layout policies.  Data
ownership is managed through ``emu::capsule`` so that the Python garbage
collector and the C++ side cooperate safely.

See also
--------

* :doc:`api/core` — API reference: ``emu::span``, ``emu::container``,
  ``emu::mdcontainer`` and related free functions
* :doc:`api/cuda` — API reference: device and managed variants
* :doc:`api/python` — API reference: pybind11 casters
