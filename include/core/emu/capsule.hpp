/// @file capsule.hpp
/// @brief Reference-counted type-erased ownership handle.
///
/// `emu::capsule` is a lightweight, manually-releasable smart pointer that wraps an arbitrary
/// heap-allocated object behind a type-erased `interface`. It supports copy (sharing ownership via
/// atomic reference counting) and move semantics, and is the primary mechanism for transferring
/// ownership of buffers across language boundaries without copying data (e.g. Python ↔ C++).
///
/// Complementary helpers:
///  - `emu::copy<T>` — tag type to force copy-construction into a capsule when an lvalue is given.
///  - `emu::make_capsule_and_keep_addr` — construct-in-place and retain a raw pointer to the object.
///  - `emu::capsule_from_range` — move an owning range into a capsule and retain a raw pointer to the range to view.

#pragma once

#include <emu/config.hpp>
#include <emu/concepts.hpp>
#include <emu/utility.hpp>
#include <emu/info.hpp>

#include <gsl/pointers>

#include <atomic>
#include <memory>
#include <ranges>
#include <tuple>
#include <unistd.h>
#include <utility>

namespace emu
{

    struct capsule;

namespace cpts
{

    /// @brief Satisfied when `T` exposes a `capsule()` member that returns (or converts to) a
    ///        `emu::capsule`, indicating that `T` manages its lifetime through a capsule.
    template <typename T>
    concept capsule_owner = requires (const T& t) {
        { t.capsule() } -> std::convertible_to<capsule>;
    };

} // namespace cpts


    /// @brief Tag wrapper that forces copy-construction of an lvalue into a capsule.
    ///
    /// Because `capsule` only accepts rvalue `DataHolder` arguments (to enforce move-only
    /// semantics), callers that intentionally want to copy an lvalue must wrap it with `copy`:
    /// @code
    ///   std::vector<float> v = ...;
    ///   emu::capsule c{ emu::copy{v} }; // copies v into the capsule
    /// @endcode
    /// @tparam T The type of the referenced value.
    template<typename T>
    struct copy
    {
        T& value;
    };

    /// @brief CTAD guide: deduces `copy<T>` from an lvalue of type `T`.
    template<typename T>
    copy(T&) -> copy<T>;

    /**
     * @brief A smart pointer-like class that allows manual release of the held object.
     */
    struct capsule
    {
        /**
         * @brief The interface for the held object.
         */
        struct interface
        {

            interface() = default;
            /**
             * @brief Destructor.
             */
            virtual ~interface() noexcept = default;

            std::atomic<long> use_count = 1; /**< The reference count of the held object. */

            /**
             * @brief Increases the reference count of the held object.
             */
            void hold() noexcept {
                ++use_count;
            }

            /**
             * @brief Decreases the reference count of the held object and returns true if the count reaches zero.
             * @return True if the reference count reaches zero, false otherwise.
             */
            bool release() noexcept {
                return (--use_count == 0);
            }

            interface(const interface&) = delete;
            interface(interface&&) = delete;
            interface& operator=(const interface&) = delete;
            interface& operator=(interface&&) = delete;
        };

        /**
         * @brief The implementation of the held object.
         * @tparam DataHolder The type of the held object.
         */
        template<typename DataHolder>
        struct DLL_LOCAL impl : interface
        {
            impl() = default;

            impl(auto&&... ds) : data_holder(EMU_FWD(ds)...) {}

            ~impl() noexcept = default;

            DataHolder data_holder; /**< The held object. */
        };

        gsl::owner<interface*> holder = nullptr; /**< Pointer to the held object. */

        /**
         * @brief Default constructor.
         */
        constexpr capsule() = default;

        /**
         * @brief Constructs a capsule object with the given held object.
         * @tparam DataHolder The type of the held object.
         * @param d The held object.
         */
        template<typename DataHolder>
            requires (not cpts::capsule_owner<DataHolder>)                  // Should not hold a capsule.
                 and (cpts::not_equivalent<DataHolder, capsule>)            // Should not be a capsule. Note: maybe handled by next line.
                 and (not std::derived_from<rm_cvref<DataHolder>, capsule>) // Should not be derived from capsule.
                 and (not std::derived_from<rm_ptr<DataHolder>, interface>) // Should not be derived from interface.
                 and (not is_lref<DataHolder>)                              // Should be movable into the impl.
        constexpr explicit capsule(DataHolder&& d)
            : holder( new impl<rm_ref<DataHolder>>( EMU_FWD(d) ) )
        {}

        /// @brief Constructs a capsule by copying the value referenced by a `emu::copy` tag.
        /// @tparam T The type of the value to copy. `const` is stripped so the stored copy is mutable.
        /// @param t Tag wrapper holding a reference to the value to copy.
        template <typename T>
        constexpr explicit capsule(copy<T> t)
            : holder( new impl< rm_const<T> >( t.value ) )
        {}

        /// @brief Constructs a capsule by extracting the capsule from a `cpts::capsule_owner`.
        ///
        /// Calls `t.capsule()` and shares ownership with the resulting capsule, incrementing
        /// the reference count.
        ///
        /// @tparam T A type satisfying `cpts::capsule_owner`.
        /// @param t The owner whose capsule will be shared.
        template <cpts::capsule_owner T>
        constexpr explicit capsule(T&& t) noexcept
            : capsule( t.capsule() )
        {}

        /// @brief Low-level constructor that adopts a raw `interface*` pointer.
        ///
        /// @param holder Raw owning pointer to an already-allocated `interface` instance.
        ///               May be `nullptr`, in which case the capsule is empty.
        /// @param borrow When `false` (default), the reference count is incremented — use this
        ///               when the pointer comes from a source that already holds a reference.
        ///               When `true`, the capsule takes the existing reference without
        ///               incrementing — use this after `make_unique` or `release()` where the
        ///               initial count of 1 is the reference being transferred.
        constexpr explicit capsule(gsl::owner<interface*> holder, bool borrow = false) noexcept
            : holder(holder)
        {
            if (holder and not borrow) holder->hold();
        }

        /**
         * @brief Copy constructor.
         * @param other The capsule object to copy from.
         */
        constexpr capsule(capsule const& other) noexcept
            : holder(other.holder)
        {
            if (holder) holder->hold();
        }

        /**
         * @brief Move constructor.
         * @param other The capsule object to move from.
         */
        constexpr capsule(capsule&& other) noexcept
        // NOLINTNEXTLINE(cppcoreguidelines-owning-memory) - lint bug with std::exchange.
            : holder(std::exchange(other.holder, nullptr))
        {}

        /**
         * @brief Copy assignment operator.
         * @param other The capsule object to copy from.
         * @return Reference to the modified capsule object.
         */
        constexpr capsule& operator=(capsule const& other) noexcept {
            reset();
            holder = other.holder;
            if (holder) holder->hold();
            return *this;
        }

        /**
         * @brief Move assignment operator.
         * @param other The capsule object to move from.
         * @return Reference to the modified capsule object.
         */
        constexpr capsule& operator=(capsule&& other) noexcept {
            reset();
            // NOLINTNEXTLINE(cppcoreguidelines-owning-memory) - lint bug with std::exchange.
            holder = std::exchange(other.holder, nullptr);
            return *this;
        }

        /**
         * @brief Destructor.
         */
        constexpr ~capsule() noexcept {
            reset();
        }

        /**
         * @brief Resets the capsule object by releasing the held object if necessary.
         */
        constexpr void reset() noexcept {
            // clang analyzer does not like the delete call here.
            manual_release(holder); //NOLINT(clang-analyzer-cplusplus.NewDelete)
            holder = nullptr;
        }

        /**
         * @brief Releases the held object and returns a pointer to it.
         *
         * The user is responsible for managing the lifetime of the returned pointer.
         * For advanced use cases implying C apis or similar.
         *
         * @return Pointer to the held object.
         */
        interface* release() noexcept {
            return std::exchange(holder, nullptr);
        }

        /// @brief Destroys any currently held object and constructs a new `T` in-place.
        ///
        /// The capsule takes exclusive ownership of the newly constructed object (reference
        /// count starts at 1). A reference to the stored object is returned so callers can
        /// interact with it without going through the type-erased `interface`.
        ///
        /// @tparam T    The concrete type to construct and store.
        /// @tparam Args Constructor argument types, deduced automatically.
        /// @param  args Arguments forwarded to `T`'s constructor.
        /// @return A reference to the newly constructed `T` inside the capsule.
        template<typename T, typename... Args>
        decay<T>& emplace(Args&&... args) {
            reset();
            auto impl_ptr = std::make_unique<capsule::impl<T>>(EMU_FWD(args)...);
            auto& ref = impl_ptr->data_holder;

            holder = impl_ptr.release();

            return ref;
        }

        /**
         * @brief Returns the reference count of the held object.
         * @return The reference count of the held object.
         */
        [[nodiscard]] constexpr long use_count() const noexcept { return holder ? static_cast<long>(holder->use_count) : 0l; }

        /**
         * @brief Conversion operator to bool.
         *
         * bool operator should always be explicit. Otherwise, it is easy to convert it to an integer.
         *
         * @return True if the capsule object holds a valid object, false otherwise.
         */
        constexpr explicit operator bool() const noexcept { return static_cast<bool>(holder); }

        /// @brief Increments the reference count of a raw `interface*` pointer.
        ///
        /// This is the low-level counterpart to `manual_release`. Prefer using the capsule
        /// copy constructor for normal ownership sharing; use this only when working
        /// directly with raw `interface*` pointers (e.g. C API interop).
        ///
        /// @param holder Pointer to the interface whose reference count is incremented.
        ///               No-op if `nullptr`.
        constexpr static void manual_hold(capsule::interface* holder) {
            if (holder) holder->hold();
        }

        /// @brief Decrements the reference count of a raw `interface*` and deletes it when it
        ///        reaches zero.
        ///
        /// The low-level counterpart to `manual_hold`. Prefer `reset()` or the capsule destructor
        /// for normal use; call this directly only when managing raw `interface*` pointers
        /// (e.g. C API interop).
        ///
        /// @param holder Owning pointer whose reference count is decremented. No-op if `nullptr`.
        constexpr static void manual_release(gsl::owner<capsule::interface*> holder) {
            if (holder) // pointer not null
                // decrement use count and check if zero
                if (bool can_delete = holder->release(); can_delete)
                    delete holder;

        }

        /// @brief Three-way comparison: ordered by the identity (address) of the held object.
        auto operator<=>(const capsule&) const = default;

        /// @brief Swaps two capsules without altering their reference counts.
        friend constexpr void swap(capsule& x, capsule& y) noexcept {
            using std::swap;
            swap(x.holder, y.holder);
        }
    };

    /**
     * @brief Construct emplace provided type T into a capsule and returns the capsule in addition
     * to a pointer to the constructed type before it becomes lost.
     *
     * @tparam T The requested T to be constructed in the capsule.
     * @param args The argument to construct the type T.
     * @return std::tuple<capsule, T*> Returns the capsule and the address of T instance.
     */
    template<typename T, typename... Args>
    std::tuple<capsule, T*> make_capsule_and_keep_addr(Args&&... args) {
        auto impl_ptr = std::make_unique<capsule::impl<T>>(EMU_FWD(args)...);
        auto* ptr = &(impl_ptr->data_holder);

        return std::forward_as_tuple(capsule(impl_ptr.release(), /* borrow = */ true), ptr);
    }

    /// @brief Gives the capsule that keeps the elements of a range alive, in addition to a
    ///        pointer to the range to view.
    ///
    /// - If `Range` satisfies `cpts::relocatable_owning_range`, the range is moved into a capsule.
    ///   Only a type that opted in through `spe::enable_relocatable_owning_range` is copied, when
    ///   given as an lvalue or a const rvalue. The returned pointer designates the range stored in
    ///   the capsule, so the elements it gives access to live as long as the capsule.
    /// - Otherwise `Range` is a borrowed range. The capsule is empty and the returned pointer
    ///   designates `range` itself.
    ///
    /// A range that is neither, such as a const rvalue `std::vector`, is rejected.
    ///
    /// @tparam Range  The range type.
    /// @param  range  The range to own or to view.
    /// @return The capsule and the address of the range to view.
    template<typename Range>
        requires cpts::relocatable_owning_range<Range> or std::ranges::borrowed_range<Range>
    constexpr auto capsule_from_range(Range&& range) noexcept(not cpts::relocatable_owning_range<Range>)
        -> std::tuple<capsule, rm_ref<Range>*>
    {
        if constexpr (cpts::relocatable_owning_range<Range>)
            return make_capsule_and_keep_addr<rm_cvref<Range>>(EMU_FWD(range));
        else
            return std::tuple<capsule, rm_ref<Range>*>(capsule(), std::addressof(range));
    }

namespace spe
{
    template<>
    struct info_t< capsule > : default_info_t< capsule >
    {
        auto format_value(const capsule &cap, fmt::format_context::iterator it) const {
            return fmt::format_to(it, "count: {}", cap.use_count());
        }
    };
} // namespace spe

} // namespace emu

/// @brief `std::hash` specialization for `emu::capsule`.
///
/// Hashes the capsule by the address of its internal `interface` pointer, so two capsules
/// sharing the same object (same holder) produce the same hash. An empty capsule (`holder ==
/// nullptr`) hashes to `std::hash<std::uintptr_t>{}(0)`.
template<>
struct std::hash<emu::capsule>
{
    std::size_t operator()(const emu::capsule& c) const noexcept
    {
        return std::hash<std::uintptr_t>{}(reinterpret_cast<std::uintptr_t>(c.holder));
    }
};
