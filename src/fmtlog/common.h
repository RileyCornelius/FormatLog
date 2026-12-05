#pragma once

/**--------------------------------------------------------------------------------------
 * Format backend
 *
 * Isolates {fmt} and std::format behind snake_case aliases and helper declarations so
 * switching backends touches only this file.
 *
 *   default                  rileyc/FmtLib (C++11)
 *   FMT_LOG_USE_STD_FORMAT    std::format (C++20, __cpp_lib_format); #error otherwise
 *-------------------------------------------------------------------------------------*/

#include <stddef.h>
#include <stdint.h>
#include "config.h"

#if defined(FMT_LOG_USE_STD_FORMAT)

#if defined(__has_include)
#if __has_include(<format>)
#include <format>
#endif
#endif

#if !defined(__cpp_lib_format)
#error "FMT_LOG_USE_STD_FORMAT requires C++20 <format>"
#undef FMT_LOG_USE_STD_FORMAT
#endif

#endif

#if defined(FMT_LOG_USE_STD_FORMAT)

#include <array>
#include <iterator>
#include <string>
#include <string_view>

#elif defined(ARDUINO)

#include <fmt.h>

#else

#include <fmt/format.h>

#endif

namespace fmtlog
{
#if defined(FMT_LOG_USE_STD_FORMAT)

    // Stack-allocated char buffer with heap fallback, matching fmt::basic_memory_buffer.
    template <size_t StackSize = FMT_LOG_BUFFER_SIZE>
    class stack_buf
    {
    public:
        using value_type = char;

        stack_buf();
        stack_buf(const stack_buf &) = delete;
        stack_buf &operator=(const stack_buf &) = delete;

        void push_back(char c);
        void append(const char *begin, const char *end);
        void clear() noexcept;

        const char *data() const noexcept;
        char *data() noexcept;
        size_t size() const noexcept;

    private:
        void spill_to_heap();

        std::array<char, StackSize> _stack;
        size_t _size;
        bool _on_heap;
        std::string _heap;
    };

    using string_view_t = std::string_view;
    using memory_buf_t = stack_buf<FMT_LOG_BUFFER_SIZE>;
    using format_args_t = std::format_args;

#if __cpp_lib_format >= 202207L
    template <typename... Args>
    using format_string_t = std::format_string<Args...>;
#else
    template <typename... Args>
    using format_string_t = std::string_view;
#endif

#else // {fmt}

    using string_view_t = fmt::string_view;
    using memory_buf_t = fmt::basic_memory_buffer<char, FMT_LOG_BUFFER_SIZE>;
    using format_args_t = fmt::format_args;

    template <typename... Args>
    using format_string_t = fmt::format_string<Args...>;

#endif // FMT_LOG_USE_STD_FORMAT

    string_view_t to_string_view(const memory_buf_t &buffer);
    void append(memory_buf_t &buffer, string_view_t text);

    void vformat_to(memory_buf_t &buffer, string_view_t format, format_args_t args);

    template <typename... Args>
    void format_to(memory_buf_t &buffer, format_string_t<Args...> format, Args &&...args);

} // namespace fmtlog
