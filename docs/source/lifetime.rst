Lifetime Management
===================

emu provides three complementary tools for lifetime management, covering
cases that the standard library handles poorly or not at all:

* :cpp:class:`emu::scoped` — RAII guard for any value or scope-exit action
* :cpp:class:`emu::capsule` — opaque, type-erased reference-counted owner
* :cpp:class:`emu::managed_object` — singleton-per-key shared objects with automatic registry

.. _lifetime-scoped:

``emu::scoped`` — RAII for arbitrary values
--------------------------------------------

:cpp:class:`emu::scoped\<T, F\>` pairs a value of type ``T`` with a cleanup
callable of type ``F``.  When the ``scoped`` goes out of scope (or is reset),
``F`` is invoked with the stored value.  The special case ``scoped<void, F>``
is a pure scope-exit guard that holds no value.

**Compared to the standard library**

``std::unique_ptr<T, D>`` is pointer-only: the deleter receives a raw
pointer and the stored type must be heap-allocated.  ``emu::scoped`` works
with *any* value — file descriptors, opaque handles, integer IDs — without
requiring a heap allocation.  For the ``void`` specialisation there is no
standard equivalent at all.

.. code-block:: cpp

    #include <emu/scoped.hpp>

    // Scope-exit guard (void variant) — close a file descriptor on exit
    {
        int fd = ::open("data.bin", O_RDONLY);
        emu::scoped guard([fd]{ ::close(fd); });
        // ... use fd ...
    } // ::close(fd) is called here

    // Value + cleanup — wrap an opaque C handle
    {
        auto ctx = emu::scoped(::create_context(), [](Context* p){ ::destroy_context(p); });
        use(*ctx);
    } // ::destroy_context called here

    // Temporarily override a variable, then restore it
    bool verbose = false;
    {
        auto restore = emu::assign_for_current_scope(verbose, true);
        run_with_logging(); // verbose == true inside this block
    } // verbose restored to false automatically

Ownership can be relinquished at any point:

.. code-block:: cpp

    auto guard = emu::scoped(fd, [](int d){ ::close(d); });
    int raw = guard.release(); // cleanup cancelled; caller owns fd now

The convenience macros ``EMU_INVOKE_AT_SCOPE_EXIT``,
``EMU_ASSIGN_FOR_CURRENT_SCOPE``, and ``EMU_ASSIGN_AT_SCOPE_EXIT`` provide
terse syntax for the most common patterns.

.. _lifetime-capsule:

``emu::capsule`` — opaque reference-counted owner
--------------------------------------------------

:cpp:class:`emu::capsule` is a type-erased, reference-counted smart pointer.
It keeps an object alive without exposing it through the capsule itself —
the stored value is accessible only through an associated non-owning view
(such as :cpp:class:`emu::span`).

**Compared to the standard library**

``std::shared_ptr<void>`` stores a typed object but still exposes the raw
``void*``, so the type is lost after the cast.  ``capsule`` is intentionally
opaque: it is not a general accessor but a *lifetime token* that can be
copied and passed around freely.  This design is central to how emu arrays
separate ownership from access — a span carries the pointer, the capsule
carries the lifetime.

.. code-block:: cpp

    #include <emu/capsule.hpp>

    // Move a vector into a capsule; the capsule now owns the memory
    std::vector<float> data = {1.f, 2.f, 3.f};
    emu::capsule cap(std::move(data));

    // Cheap copy — both caps share ownership; memory freed when both die
    emu::capsule cap2 = cap;
    assert(cap.use_count() == 2);

    // Typical use: tie a capsule to a non-owning span so the span stays valid
    auto [owner, ptr] = emu::make_capsule_and_keep_addr<std::vector<int>>(
        std::initializer_list<int>{10, 20, 30});
    emu::span<int> view(ptr->data(), ptr->size(), owner);
    // view remains valid as long as 'owner' (or any copy of it) is alive

Capsule also supports a manual ``release()`` for handing off ownership to a
C API (e.g., Python's capsule mechanism or DLPack's ``deleter``).

.. _lifetime-managed-object:

``emu::managed_object`` — singleton-per-key shared objects
-----------------------------------------------------------

:cpp:class:`emu::managed_object\<Key, Value\>` is a CRTP base class that
maintains a **global, thread-safe registry** mapping keys of type ``Key`` to
live instances of ``Value``.  When the last ``shared_ptr`` to an instance is
destroyed the map entry is automatically removed.

**Compared to the standard library**

The standard library has no equivalent.  The common hand-rolled pattern —
``static unordered_map<Key, weak_ptr<T>>`` guarded by a mutex — is exactly
what ``managed_object`` encapsulates, with correct cleanup on last-reference
drop and thread safety built in.

.. code-block:: cpp

    #include <emu/managed_object.hpp>

    struct GpuContext : emu::managed_object<int, GpuContext> {

        explicit GpuContext(int device) : device_(device) {
            cudaSetDevice(device_);
        }

        // Factory: return existing instance for this device, or create one
        static std::shared_ptr<GpuContext> get(int device) {
            auto [ptr, created] = try_emplace(device, device);
            return ptr;
        }

        int device_;
    };

    auto ctx_a = GpuContext::get(0); // creates the context for device 0
    auto ctx_b = GpuContext::get(0); // returns the same instance
    assert(ctx_a.get() == ctx_b.get());

    // When both ctx_a and ctx_b are destroyed, the map entry is removed
    // and the GpuContext destructor runs exactly once.

Three creation strategies are available:

* ``try_emplace`` — returns the existing instance if found, creates otherwise
* ``try_emplace_invoke`` — same, but uses a factory callable for deferred construction
* ``emplace_or_throw`` — creates a new instance and throws if the key already exists
