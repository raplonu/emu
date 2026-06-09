#pragma once

#include <emu/associative_container.hpp>
#include <emu/error.hpp>
#include <emu/optional.hpp>
#include <memory>

namespace emu
{

namespace cpts
{

    /**
     * @brief Satisfied when `Fn` is callable with `Args` and its return type is convertible to `RetType`.
     */
    template<typename Fn, typename RetType, typename ...Args>
    concept invocable_return_convertible_to = requires(Fn fn, Args&&... args) {
        { fn(std::forward<Args>(args)...) } -> std::convertible_to<RetType>;
    };

} // namespace cpts

    /**
     * @brief Base class for managed object.
     *
     * This class is a base class for managed object. It relies on a singleton map to store the weak pointer to the object.
     *
     *
     * @tparam Key The key type to store the object.
     * @tparam Value The value type to store.
     */
    template <typename Key, typename Value>
    class managed_object : public std::enable_shared_from_this<Value>
    {
    public:
        /// Owning handle to a managed `Value` instance.
        using s_value_type = std::shared_ptr<Value>;
        /// Non-owning handle used internally to detect object expiry.
        using w_value_type = std::weak_ptr<Value>;

        /// Singleton registry mapping keys to live (weak) `Value` instances.
        using map_t = emu::unordered_map<Key, w_value_type>;

        /// Return type of `try_emplace`: the shared pointer and a flag indicating whether the object was newly created.
        using pair_t = std::pair<s_value_type, bool>;

    protected:
        /// @brief Returns the process-lifetime singleton holding the registry map and its mutex.
        static std::pair<map_t, std::mutex>& ressource() {
            static std::pair<map_t, std::mutex> instance;
            return instance;
        }

        /**
         * @brief Custom deleter attached to every managed `shared_ptr`.
         *
         * When the last owner releases the pointer, this deleter removes the entry
         * from the registry before freeing the object, keeping the map free of stale keys.
         */
        struct deleter {

            /// The key under which this object is registered.
            Key name;

            /// Erases the registry entry for `name`, then destroys the object.
            void operator()(Value* ptr) const {
                auto& [map, mutex] = ressource();
                std::lock_guard lg(mutex);

                // First we remove the object from the map.
                map.erase(name);

                std::default_delete<Value>{}(ptr);
            }
        };

        /**
         * @brief Looks up an existing object by key.
         * @return A `shared_ptr` to the live object, or `nullptr` if not found or already expired.
         */
        template<typename KKey>
        static auto get(KKey&& key) -> s_value_type {
            auto& [map, mutex] = ressource();
            std::lock_guard lg(mutex);

            auto it = map.find(key);
            if (it == map.end()) return nullptr;

            return it->second.lock();
        }

        /**
         * @brief Unconditionally inserts a new entry into `map` using the provided factory.
         * @note This is a low-level helper that does not lock the mutex; callers are responsible for synchronisation.
         */
        template<typename KKey, typename Fn>
        static auto auto_emplace(map_t& map, Key && key, Fn && fn)
        {
            return map.emplace(
                key, s_value_type(fn(), deleter{Key(key)}));

        }

        /**
         * @brief Creates a new object via `fn` if `key` is absent or its weak pointer has expired;
         *        otherwise returns the existing object.
         * @return `{ptr, true}` if a new object was created, `{ptr, false}` if an existing one was reused.
         */
        template<typename KKey, cpts::invocable_return_convertible_to<Value*> Fn>
        static pair_t try_emplace_invoke(KKey&& key, Fn && fn)
        {
            auto& [map, mutex] = ressource();
            std::lock_guard lg(mutex);

            auto it = map.find(key);
            if (it != map.end()) {
                // check if weak ptr is not expired, should never happen
                // but retreving the shared ptr force you to perform the check.
                if (auto s_ptr = it->second.lock(); s_ptr) return {s_ptr, false};
            }

            return pair_t{map.emplace(
                key, s_value_type(fn(), deleter{Key(key)})).first->second, true};
        }

        /**
         * @brief Try to emplace a new object in the map. If the key already exists and the weak pointer is not expired,
         * it returns the shared pointer and false. Otherwise, it creates a new object with the provided arguments,
         * emplace it in the map and return the shared pointer and true.
         *
         * @tparam KKey The key type to store the object. It can be different from the Key template parameter, but it should be convertible to it.
         * @tparam Args The arguments type to create the object. It should be the same as the Value constructor arguments.
         * @param key The key to store the object.
         * @param args The arguments to create the object.
         * @return pair_t The shared pointer to the object and a boolean indicating if the object was created or not.
         */
        template <typename KKey, typename... Args>
        static pair_t try_emplace(KKey&& key, Args&&... args) {
            return try_emplace_invoke(EMU_FWD(key), [&] () -> Value* {
                return new Value(EMU_FWD(args)...);
            });
        }

        /**
         * @brief Creates a new object via `fn` and registers it under `key`.
         * @return The new `shared_ptr` on success, or `errc::managed_object_already_exists` if `key` is already live.
         */
        template<typename KKey, cpts::invocable_return_convertible_to<Value*> Fn>
        static auto emplace_or_error_invoke(KKey&& key, Fn && fn) -> result<s_value_type>
        {
            auto& [map, mutex] = ressource();
            std::lock_guard lg(mutex);

            auto it = map.find(key);
            EMU_TRUE_OR_RETURN_UN_EC(it == map.end(), errc::managed_object_already_exists);

            s_value_type res(fn(), deleter{Key(key)});

            map.emplace(key, res);

            return res;
        }

        /**
         * @brief Convenience wrapper for `emplace_or_error_invoke` that constructs `Value` with `args`.
         * @return The new `shared_ptr` on success, or `errc::managed_object_already_exists` if `key` is already live.
         */
        template <typename KKey, typename... Args>
        static auto emplace_or_error(KKey&& key, Args&&... args) -> result<s_value_type> {
            return emplace_or_error_invoke(EMU_FWD(key), [&] () -> Value* {
                return new Value(EMU_FWD(args)...);
            });
        }

        /**
         * @brief Creates a new object via `fn`; throws if `key` already exists.
         * @throws `std::system_error` (or similar) wrapping `errc::managed_object_already_exists`.
         */
        template<typename KKey, cpts::invocable_return_convertible_to<Value*> Fn>
        static auto emplace_or_throw_invoke(KKey&& key, Fn && fn) -> s_value_type
        {
            return EMU_UNWRAP_RES_OR_THROW(emplace_or_error_invoke(EMU_FWD(key), EMU_FWD(fn)));
        }

        /**
         * @brief Convenience wrapper for `emplace_or_throw_invoke` that constructs `Value` with `args`.
         * @throws `std::system_error` (or similar) wrapping `errc::managed_object_already_exists`.
         */
        template <typename KKey, typename... Args>
        static auto emplace_or_throw(KKey&& key, Args&&... args) -> s_value_type {
            return EMU_UNWRAP_RES_OR_THROW(emplace_or_error(EMU_FWD(key), EMU_FWD(args)...));
        }

    public:
        /**
         * @brief Get the shared pointer to the object.
         * 
         * It requires that the Value type inherits from std::enable_shared_from_this which is not
         * enforced if derived class is not inheriting from managed_object.
         * 
         * @return s_value_type 
         */
        s_value_type getptr()
            requires std::is_base_of_v<std::enable_shared_from_this<Value>, Value>
        {
            return this->shared_from_this();
        }

    };

} // namespace emu
