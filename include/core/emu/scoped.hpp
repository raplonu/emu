#pragma once

#include <emu/macro.hpp>
#include <emu/concepts.hpp>
#include <emu/utility.hpp>

#include <utility>

namespace emu
{

    /**
     * @brief A scoped object that calls a destructor when it goes out of scope.
     *
     * @tparam T The type of the object to be destroyed.
     * @tparam F The type of the destructor function.
     */
    template<typename T, typename F>
    struct scoped
    {
        /// The type of the object to be destroyed.
        using value_type = T;
        /// The type of the destructor function.
        using function_type = F;

        /// `true` when invoking `function_(value_)` is `noexcept`.
        static constexpr bool noexcept_invoke = std::is_nothrow_invocable_v<function_type, value_type>;

        /**
         * @brief Default constructor.
         *
         */
        constexpr scoped() = default;

        /**
         * @brief Constructs a scoped object with the given value and destructor function.
         *
         * @tparam T1 The type of the value.
         * @param value The value to be stored.
         * @param owning Flag indicating ownership of the value.
         */
        template<cpts::not_derived_from<scoped> T1>
        constexpr scoped(T1 && value, bool owning = true)
            EMU_NOEXCEPT_EXPR(value_type(EMU_FWD(value)), function_type())
            :value_(EMU_FWD(value))
            , function_()
            , owning_(owning)
        {}

        /**
         * @brief Constructs a scoped object with the given value, destructor function, and ownership flag.
         *
         * @tparam T1 The type of the value.
         * @tparam F1 The type of the destructor function.
         * @param value The value to be stored.
         * @param function The destructor function.
         * @param owning Flag indicating ownership of the value.
         */
        template<typename T1, cpts::not_equivalent<bool> F1>
        constexpr scoped(T1 && value, F1 && function, bool owning = true)
            EMU_NOEXCEPT_EXPR(value_type(EMU_FWD(value)), function_type(EMU_FWD(function)))
            : value_(EMU_FWD(value))
            , function_(EMU_FWD(function))
            , owning_(owning)
        {}

        /// @brief Copy constructor (deleted — scoped objects are move-only).
        scoped(const scoped & oc) = delete;

        /**
         * @brief Move constructor.
         *
         * @param oc The scoped object to be moved.
         */
        constexpr scoped(scoped && oc)
            EMU_NOEXCEPT_EXPR(value_type(std::move(oc.value_)), function_type(std::move(oc.function_)))
            : value_(std::move(oc.value_))
            , function_(std::move(oc.function_))
            , owning_(std::exchange(oc.owning_, false))
        {}

        /// @brief Copy assignment (deleted — scoped objects are move-only).
        scoped& operator=(const scoped & oc) = delete;

        /**
         * @brief Move assignment operator.
         *
         * @param oc The scoped object to be moved.
         * @return scoped& The reference to the moved scoped object.
         */
        scoped& operator=(scoped && oc)
            noexcept(noexcept_invoke and noexcept(std::declval<value_type&>() = std::move(oc.value_), std::declval<function_type&>() = std::move(oc.function_)))
        {
            invoke();

            value_    = std::move(oc.value_);
            function_ = std::move(oc.function_);
            owning_ = std::exchange(oc.owning_, false);

            return *this;
        };

        /**
         * @brief Destructor.
         *
         */
        ~scoped() noexcept(noexcept_invoke) {
            invoke();
        }

        /// @brief Returns a mutable reference to the stored value.
        constexpr value_type& value() & noexcept { return value_; }
        /// @brief Returns a const reference to the stored value.
        constexpr const value_type& value() const& noexcept { return value_; }
        /// @brief Returns the stored value by move (leaves the scoped in a valid but unspecified state).
        constexpr value_type value() && noexcept { return std::move(value_); }

        /**
         * @brief Dereference operator.
         *
         * @return T& The reference to the stored value.
         */
        constexpr T& operator*() noexcept {
            return value_;
        }

        /**
         * @brief Const dereference operator.
         *
         * @return const T& The const reference to the stored value.
         */
        constexpr const T& operator*() const noexcept {
            return value_;
        }

        // TODO: Adds value methods.
        // TODO: Adds support for rvalue this (&&) methods.

        /**
         * @brief Releases ownership of the stored value.
         *
         * @return T The released value.
         */
        constexpr T release()
            EMU_NOEXCEPT_EXPR(std::move(std::declval<value_type&>()))
        {
            owning_ = false;
            return std::move(value_);
        }

        /**
         * @brief Resets the stored value and ownership flag.
         *
         * @tparam T1 The type of the new value.
         * @param new_value The new value to be stored.
         * @param owning Flag indicating ownership of the new value.
         */
        template<typename T1>
        constexpr void reset(T1 && new_value, bool owning = true)
            noexcept(noexcept_invoke and noexcept(std::declval<value_type&>() = EMU_FWD(new_value)))
        {
            invoke();
            value_ = EMU_FWD(new_value);
            owning_ = owning;
        }

        /**
         * @brief Resets the stored value, destructor function, and ownership flag.
         *
         * @tparam T1 The type of the new value.
         * @tparam F1 The type of the new destructor function.
         * @param new_value The new value to be stored.
         * @param new_function The new destructor function.
         * @param owning Flag indicating ownership of the new value.
         */
        template<typename T1, typename F1>
        constexpr void reset(T1 && new_value, F1 && new_function, bool owning = true)
            noexcept(noexcept_invoke
                and noexcept(std::declval<value_type&>() = EMU_FWD(new_value))
                and noexcept(std::declval<function_type&>() = EMU_FWD(new_function)))
        {
            invoke();
            value_ = EMU_FWD(new_value);
            function_ = EMU_FWD(new_function);
            owning_ = owning;
        }

        /**
         * @brief Checks if the scoped object owns the value.
         *
         * @return bool True if the scoped object owns the value, false otherwise.
         */
        constexpr bool owning() const noexcept {
            return owning_;
        }

    private:
        /**
         * @brief Invokes the destructor function if the scoped object owns the value.
         *
         */
        void invoke() noexcept(noexcept_invoke) {
            if (owning_) function_(value_);
        }

    private:
        value_type value_;
        function_type function_;
        bool owning_ = false;
    };

    /**
     * @brief Specialisation of `scoped` for value-less cleanup actions.
     *
     * Stores only a callable `F` and invokes it with no arguments on destruction.
     * Useful for "run this at scope exit" patterns where no resource handle is needed.
     *
     * @tparam F The type of the cleanup function.
     */
    template<typename F>
    struct scoped<void, F>
    {
        /// Void — this specialisation holds no value.
        using value_type = void;
        /// The type of the cleanup function.
        using function_type = F;

        /// `true` when invoking `function_()` is `noexcept`.
        static constexpr bool noexcept_invoke = EMU_NOEXCEPT_EXPR(std::declval<function_type&>()());

        /// @brief Default constructor. Creates a non-owning instance with a default-constructed function.
        constexpr scoped() = default;

        /**
         * @brief Constructs a scoped cleanup with the given function.
         * @param function The callable to invoke on destruction.
         * @param owning   If `false`, the function will not be called on destruction.
         */
        template<cpts::not_derived_from<scoped> F1>
        constexpr scoped(F1 function, bool owning = true)
            EMU_NOEXCEPT_EXPR(function_type(EMU_FWD(function))):
            function_(EMU_FWD(function)), owning_(owning)
        {}

        /// @brief Copy constructor (deleted — scoped objects are move-only).
        scoped(const scoped & oc) = delete;

        /// @brief Move constructor. Transfers ownership; the moved-from object becomes non-owning.
        constexpr scoped(scoped && oc)
            EMU_NOEXCEPT_EXPR(function_type(std::move(oc.function_)))
        :
            function_(std::move(oc.function_)),
            owning_(std::exchange(oc.owning_, false))
        {}

        /// @brief Copy assignment (deleted — scoped objects are move-only).
        scoped& operator=(const scoped & oc) = delete;

        /// @brief Move assignment. Invokes the current function if owning, then takes over `oc`.
        scoped& operator=(scoped && oc)
            noexcept(noexcept_invoke and noexcept(std::declval<function_type&>() = std::move(oc.function_)))
        {
            invoke();

            function_ = std::move(oc.function_);
            owning_ = std::exchange(oc.owning_, false);

            return *this;
        };

        /// @brief Destructor. Invokes the stored function if this object is owning.
        ~scoped() noexcept(noexcept_invoke) {
            invoke();
        }

        /// @brief Releases ownership; the stored function will not be called on destruction.
        constexpr void release() noexcept {
            owning_ = false;
        }

        /**
         * @brief Immediately invokes the stored function (if owning), then re-arms with `owning`.
         * @param owning Whether the scoped object should be owning after the reset.
         */
        constexpr void reset(bool owning = true)
            noexcept(noexcept_invoke)
        {
            invoke();
            owning_ = owning;
        }

        /// @brief Returns `true` if the cleanup function will be called on destruction.
        constexpr bool owning() const noexcept {
            return owning_;
        }

    private:
        /// Invokes the function if this object is owning.
        void invoke() {
            if (owning_) function_();
        }

    private:
        function_type function_;
        bool owning_ = true;
    };

    /// @brief Deduction guide: `scoped(value, fn)` → `scoped<decay_t<T>, decay_t<F>>`.
    template<typename T, typename F>
    scoped(T&&, F&&) -> scoped<std::decay_t<T>, std::decay_t<F>>;

    /// @brief Deduction guide: `scoped(value, fn, owning)` → `scoped<decay_t<T>, decay_t<F>>`.
    template<typename T, typename F>
    scoped(T&&, F&&, bool) -> scoped<std::decay_t<T>, std::decay_t<F>>;

    /// @brief Deduction guide: move from another `scoped<T, F>` preserves template arguments.
    template<typename T, typename F>
    scoped(scoped<T, F>&&) -> scoped<T, F>;

    /// @brief Deduction guide: `scoped(fn)` → `scoped<void, decay_t<F>>`.
    template<typename F>
    scoped(F&&) -> scoped<void, std::decay_t<F>>;

    /// @brief Deduction guide: `scoped(fn, owning)` → `scoped<void, decay_t<F>>`.
    template<typename F>
    scoped(F&&, bool) -> scoped<void, std::decay_t<F>>;

namespace detail
{

    /// @brief Default deleter used by `scoped_ptr`: calls `delete` on the pointer.
    struct deleter {
        template<typename T>
        void operator()(T* ptr) {
            delete ptr;
        }
    };

} // namespace detail

    /**
     * @brief Alias for a scoped pointer.
     *
     * @tparam T The type of the pointer.
     * @tparam Deleter The type of the deleter function.
     */
    template<typename T, typename Deleter = detail::deleter>
    using scoped_ptr = scoped<T*, Deleter>;

    /**
     * @brief Assigns a new value to a variable for the current scope.
     *
     * @tparam T The type of the variable.
     * @tparam V The type of the new value.
     * @param t The variable to be assigned.
     * @param v The new value to be assigned.
     * @return scoped A scoped object that assigns the old value back to the variable when it goes out of scope.
     */
    template<typename T, typename V>
    constexpr auto assign_for_current_scope(T & t, V && v)
        EMU_NOEXCEPT_EXPR(std::exchange(t, EMU_FWD(v)))
    {
        auto old = std::exchange(t, EMU_FWD(v));
        return scoped([&t, old = std::move(old)]{ t = std::move(old); });
    }

    /**
     * @brief Assigns `v` to `t` when the returned scoped guard is destroyed.
     *
     * Unlike `assign_for_current_scope`, the assignment happens at the *end* of
     * the scope rather than immediately, and the original value is not preserved.
     *
     * @param t The variable to assign to on scope exit.
     * @param v The value to assign.
     * @return A scoped guard that performs the assignment on destruction.
     */
    template<typename T, typename V>
    constexpr auto assign_at_scope_exit(T & t, V && v)
    {
        return scoped([&t, v = std::move(v)]{ t = std::move(v); });
    }


} // namespace emu

/// @brief Invokes `F` (a callable expression) when the current scope exits.
#define EMU_INVOKE_AT_SCOPE_EXIT(F) \
    const ::emu::scoped EMU_UNIQUE_NAME(invoke_at_scope_exit)(F)

/// @brief Assigns `V` to `T` immediately and restores the original value when the scope exits.
#define EMU_ASSIGN_FOR_CURRENT_SCOPE(T, V) \
    const auto EMU_UNIQUE_NAME(assign_value_for_scope) = ::emu::assign_for_current_scope(T, V)

/// @brief Assigns `V` to `T` when the current scope exits.
#define EMU_ASSIGN_AT_SCOPE_EXIT(T, V) \
    const auto EMU_UNIQUE_NAME(assign_value_at_scope_exit) = ::emu::assign_at_scope_exit(T, V)
