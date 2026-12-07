#pragma once

#include <emu/type_name.hpp>
#include <emu/concepts.hpp>

#include <fmt/core.h>
#include <fmt/ranges.h>

namespace emu
{

namespace detail
{

    // Sentinel for non-formattable types; the formatter below emits "unkown type <name>".
    template<typename T>
    struct unkown_type_printer {};

} // namespace detail

    // Returns t directly if formattable, otherwise a sentinel that formats as "unkown type".
    // Avoids a hard compile error when printing mixed-type diagnostics.
    template<typename T>
    constexpr decltype(auto) try_print(const T& t) {
        if constexpr (cpts::formattable<T>)
            return t;
        else
            return detail::unkown_type_printer<T>{};
    }

    // Overload with an explicit fallback value for non-formattable types.
    template<typename T, typename D>
    constexpr decltype(auto) try_print(const T& t, const D& default_value) {
        if constexpr (cpts::formattable<T>)
            return t;
        else
            return default_value;
    }

namespace spe
{
    // Base info implementation: format_type emits the demangled type name;
    // format_value emits the value and its address (only when T is formattable).
    template <typename T>
    struct default_info_t
    {
        constexpr auto format_type(fmt::format_context::iterator it) const {
            return fmt::format_to(it, "{}", type_name<T>);
        }

        constexpr auto format_value(const T &t, fmt::format_context::iterator it) const {
            if constexpr (emu::cpts::formattable<T>) {
                return fmt::format_to(it, "{} @ {}", t, fmt::ptr(std::addressof(t)));
            }
        }
    };

    // Customization point: specialize info_t<T> to override type/value formatting
    // for a specific type without touching default_info_t.
    template <typename T>
    struct info_t : default_info_t<T>
    {};

} // namespace spe

namespace detail
{

    // Bundles a const reference to the value with its associated info object so
    // formatting can be deferred until the fmt::formatter fires.
    template <typename T>
    struct info_holder_t
    {
        const T &t;
        spe::info_t<T> info;

        template <typename... Args>
        info_holder_t(const T &t, Args&&... args)
            : t(t), info{EMU_FWD(args)...}
        {}

        constexpr auto format_type(fmt::format_context::iterator it) const {
            return info.format_type(it);
        }

        constexpr auto format_value(fmt::format_context::iterator it) const {
            return info.format_value(t, it);
        }
    };

} // namespace detail

    // Writes only the type portion of the info string into an existing iterator.
    template<typename T, typename... Args>
    auto format_type_info(fmt::format_context::iterator it, Args&&... args) {
        return spe::info_t<T>{EMU_FWD(args)...}.format_type(it);
    }

    // Writes only the value portion of the info string into an existing iterator.
    template<typename T, typename... Args>
    auto format_value_info(const T &t, fmt::format_context::iterator it, Args&&... args) {
        return spe::info_t<T>{EMU_FWD(args)...}.format_value(t, it);
    }

    // Creates an info_holder_t for t, which is formattable as "type\tvalue @ addr".
    template <typename T, typename... Args>
    constexpr auto info(const T &t, Args&&... args) {
        return detail::info_holder_t<T>{t, EMU_FWD(args)...};
    }

    // Convenience wrapper: formats info(t) directly into a std::string.
    template<typename T, typename... Args>
    std::string info_str(const T &t, Args&&... args) {
        return fmt::to_string(info(t, EMU_FWD(args)...));
    }

    // Thin wrapper that lets fmt-formattable values be streamed into a std::ostream
    // without requiring a hand-written operator<< for every type.
    template<cpts::formattable T>
    struct via_fmt { const T& t; };

    // Writes w.t into o by routing through fmt, reusing its formatter specialization.
    template<cpts::formattable T>
    std::ostream& operator<<(std::ostream& o, via_fmt<T> w)
    {
        //TODO: replace this with fmt::print(o, "{}", w.t) when I have the time.
        fmt::format_to(std::ostream_iterator<char>(o), "{}", w.t);
        return o;
    }

} // namespace emu

// fmt::formatter for the non-formattable sentinel; emits "unkown type <demangled name>".
template <typename T>
struct fmt::formatter<emu::detail::unkown_type_printer<T>> {

    constexpr auto parse(format_parse_context &ctx) -> format_parse_context::iterator {
        return ctx.begin();
    }

    auto format(const emu::detail::unkown_type_printer<T> & /* p */, format_context &ctx) const -> format_context::iterator {
        return fmt::format_to(ctx.out(), "unkown type {}", emu::type_name<T>);
    }
};

// fmt::formatter for info_holder_t: emits "<type>\t<value> @ <addr>".
template <typename T>
struct fmt::formatter<emu::detail::info_holder_t<T>> {

    constexpr auto parse(format_parse_context &ctx) -> format_parse_context::iterator {
        return ctx.begin();
    }

    auto format(const emu::detail::info_holder_t<T> &p, format_context &ctx) const -> format_context::iterator {
        auto it = p.format_type(ctx.out());
        it = fmt::format_to(it, "\t");
        return p.format_value(it);
    }
};
