Core
====

API reference for the ``emucore`` library (``include/core/emu/``).

.. contents:: Contents
   :local:
   :depth: 2

Array Abstractions
------------------

Spans
~~~~~

Defined in ``emu/span.hpp`` and ``emu/host/span.hpp``.

.. doxygenstruct:: emu::span
   :project: emu
   :members:

.. doxygenstruct:: emu::host::span
   :project: emu
   :members:

Containers
~~~~~~~~~~

Defined in ``emu/container.hpp`` and ``emu/host/container.hpp``.

.. doxygenstruct:: emu::container
   :project: emu
   :members:

.. doxygenfunction:: emu::make_container
   :project: emu

.. doxygenstruct:: emu::host::container
   :project: emu
   :members:

.. doxygenfunction:: emu::host::make_container
   :project: emu

Multi-dimensional Spans
~~~~~~~~~~~~~~~~~~~~~~~

Defined in ``emu/mdspan.hpp`` and ``emu/host/mdspan.hpp``.

``emu::mdspan`` is a type alias for ``std::experimental::mdspan``. See ``emu/mdspan.hpp``.

.. doxygenstruct:: emu::host::mdspan
   :project: emu
   :members:

Multi-dimensional Containers
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Defined in ``emu/mdcontainer.hpp`` and ``emu/host/mdcontainer.hpp``.

.. doxygenstruct:: emu::mdcontainer
   :project: emu
   :members:

.. doxygenstruct:: emu::host::mdcontainer
   :project: emu
   :members:

Submdspan
~~~~~~~~~

Defined in ``emu/submdspan.hpp``. Provides slicing utilities for multi-dimensional views and containers:
``emu::submdspan()``, ``emu::submdcontainer()``, ``emu::sub()`` (unified entry point), and ``emu::sl()`` (slice helper).
See the header for the full overload set.

Storage
~~~~~~~

Defined in ``emu/storage.hpp``.

.. doxygenstruct:: emu::ref_storage
   :project: emu
   :members:

.. doxygenstruct:: emu::local_storage
   :project: emu
   :members:

.. doxygenstruct:: emu::dynamic_storage
   :project: emu
   :members:

Concepts & Traits
-----------------

Concepts
~~~~~~~~

Defined in ``emu/concepts.hpp``.

.. doxygennamespace:: emu::cpts
   :project: emu
   :members:

Tensor Traits
~~~~~~~~~~~~~

Defined in ``emu/tensor_traits.hpp``.

.. doxygenstruct:: emu::tensor_traits
   :project: emu
   :members:

Error Handling
--------------

Error Codes
~~~~~~~~~~~

Defined in ``emu/error.hpp``.

.. doxygenenum:: emu::errc
   :project: emu

.. doxygentypedef:: emu::return_type
   :project: emu

.. doxygentypedef:: emu::result
   :project: emu

.. doxygentypedef:: emu::flat_result
   :project: emu

.. doxygenfunction:: emu::make_error_code
   :project: emu

.. doxygenfunction:: emu::pretty
   :project: emu

``emu::make_unexpected()`` and ``emu::throw_error()`` are available in overloaded form in ``emu/error.hpp``.

Expected
~~~~~~~~

Defined in ``emu/expected.hpp``.

``emu::expected<T, E>`` and ``emu::unexpected<E>`` are re-exported from ``tl::expected``. See ``emu/expected.hpp``.

.. doxygenfunction:: emu::fwd_error
   :project: emu

.. doxygenfunction:: emu::get_first_error
   :project: emu

.. doxygenfunction:: emu::map_all
   :project: emu

.. doxygenfunction:: emu::and_then_all
   :project: emu

Optional
~~~~~~~~

Defined in ``emu/optional.hpp``.

``emu::optional<T>`` is re-exported from ``tl::optional``. See ``emu/optional.hpp`` for the full API including
``value_or_emplace()``, ``value_or_create()``, ``value_or_invoke()``, and related utilities.

Lifetime Management
-------------------

Capsule
~~~~~~~

Reference-counted smart handle for arbitrary owned data. The bridge between C++ owned memory and Python consumers.

Defined in ``emu/capsule.hpp``.

.. doxygenstruct:: emu::capsule
   :project: emu
   :members:

``emu::make_capsule_and_keep_addr<T>(args...)`` constructs ``T`` into a capsule and returns both the capsule and a pointer to the constructed object.

``emu::capsule_from_range(range)`` returns a capsule and a pointer to the range to view. An rvalue owning range is moved into the capsule and the pointer designates the stored range. A borrowed range, such as an lvalue or a ``std::span``, gives an empty capsule and a pointer to the range itself. A type that specializes ``emu::spe::enable_relocatable_owning_range`` to ``true`` is copied into the capsule when given as an lvalue. See ``emu/capsule.hpp``.

Scoped
~~~~~~

Defined in ``emu/scoped_base.hpp`` and ``emu/scoped.hpp``.

.. doxygenstruct:: emu::scoped_base
   :project: emu
   :members:

.. doxygenstruct:: emu::scoped
   :project: emu
   :members:

Managed Object
~~~~~~~~~~~~~~

Defined in ``emu/managed_object.hpp``.

.. doxygenclass:: emu::managed_object
   :project: emu
   :members:

Type System
-----------

Type Traits
~~~~~~~~~~~

Defined in ``emu/type_traits.hpp``. Provides type aliases (``emu::tid``, ``emu::rm_cv``, ``emu::rm_cvref``, etc.),
bool trait variables (``emu::is_const``, ``emu::is_ref``, ``emu::is_ptr``, etc.), and the following utility types:

.. doxygenstruct:: emu::use_default
   :project: emu

.. doxygenstruct:: emu::type_pack
   :project: emu
   :members:

Type Names
~~~~~~~~~~

Defined in ``emu/type_name.hpp``.

.. doxygenstruct:: emu::type_name_t
   :project: emu
   :members:

.. doxygenstruct:: emu::numeric_name_t
   :project: emu
   :members:

.. doxygenfunction:: emu::type_name_of
   :project: emu

String View
~~~~~~~~~~~

Defined in ``emu/cstring_view.hpp``.

.. doxygenclass:: emu::basic_cstring_view
   :project: emu
   :members:

.. doxygentypedef:: emu::cstring_view
   :project: emu

Utilities
---------

General
~~~~~~~

Defined in ``emu/utility.hpp``. Provides pointer cast utilities (``b_ptr_of``, ``v_ptr_of``, ``rest``),
allocator helpers (``rebind_alloc``), and type aliases (``emu::size_t``, ``emu::byte``, ``emu::string_view``).

String
~~~~~~

Defined in ``emu/string.hpp``.

.. doxygenfunction:: emu::from_chars
   :project: emu

.. doxygenfunction:: emu::split_string
   :project: emu

.. doxygenfunction:: emu::split_string_no_empty
   :project: emu

Hash
~~~~

Defined in ``emu/hash.hpp``.

.. doxygenstruct:: emu::string_hash
   :project: emu
   :members:

.. doxygenstruct:: emu::hash
   :project: emu
   :members:

Math
~~~~

Defined in ``emu/math.hpp``.

.. doxygennamespace:: emu::math
   :project: emu
   :members:

Ostream
~~~~~~~

Defined in ``emu/ostream.hpp``.

.. doxygenstruct:: emu::as_fmt
   :project: emu
   :members:

Functors
~~~~~~~~

Defined in ``emu/functor.hpp``. Provides ``emu::transform``, ``emu::as<T>``, and ``emu::unwrap_error`` as generic
functor objects, along with the ``emu::spe::transform`` and ``emu::spe::unwrap_error`` customization-point structs.

Info
~~~~

Defined in ``emu/info.hpp``.

.. doxygenfunction:: emu::format_type_info
   :project: emu

.. doxygenfunction:: emu::format_value_info
   :project: emu

.. doxygenfunction:: emu::info
   :project: emu

.. doxygenfunction:: emu::info_str
   :project: emu

Pointer
~~~~~~~

Defined in ``emu/pointer.hpp``.

.. doxygenstruct:: emu::pointer_descriptor
   :project: emu
   :members:

.. doxygenfunction:: emu::pointer_descritor_of
   :project: emu

``emu::get_device_of_pointer()`` is available in overloaded form (raw ``byte*`` and templated ``T*``). See ``emu/pointer.hpp``.

DLPack
------

Defined in ``emu/dlpack.hpp``.

.. doxygennamespace:: emu::dlpack
   :project: emu
   :members:

Macros
------

General
~~~~~~~

Defined in ``emu/macro.hpp``.

.. doxygenfile:: macro.hpp
   :project: emu

Assertions
~~~~~~~~~~

Defined in ``emu/assert.hpp``.

.. doxygenfile:: assert.hpp
   :project: emu

Configuration
~~~~~~~~~~~~~

Defined in ``emu/config.hpp``.

.. doxygenfile:: config.hpp
   :project: emu

Debug
~~~~~

Defined in ``emu/debug.hpp``.

.. doxygenstruct:: emu::Error
   :project: emu
   :members:
