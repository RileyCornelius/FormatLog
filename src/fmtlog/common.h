#pragma once

#include <iterator>
#include <stddef.h>
#include <type_traits>
#include "config.h"

#if defined(FMT_LOG_USE_STD_FORMAT) && defined(FMT_LOG_USE_ETL_FORMAT)
#error "Define only one of FMT_LOG_USE_STD_FORMAT and FMT_LOG_USE_ETL_FORMAT"
#elif defined(FMT_LOG_USE_ETL_FORMAT)
#include <etl/format.h>
#elif defined(FMT_LOG_USE_STD_FORMAT)
#if defined(__has_include) && __has_include(<format>)
#include <format>
#endif
// libstdc++ 13 and 14 ship std::format_string while reporting __cpp_lib_format 202110L.
#if !defined(__cpp_lib_format) || \
    (__cpp_lib_format < 202207L && (!defined(_GLIBCXX_RELEASE) || _GLIBCXX_RELEASE < 13))
#error "FMT_LOG_USE_STD_FORMAT requires C++20 <format> with std::format_string"
#endif
#include <string_view>
#elif defined(ARDUINO)
#include <fmt.h>
#else
#include <fmt/format.h>
#endif

#if defined(FMT_LOG_USE_STD_FORMAT) || defined(FMT_LOG_USE_ETL_FORMAT)
#include "stack_buffer.h"
#if defined(ARDUINO)
#include <WString.h>
#endif
#endif

#if defined(FMT_LOG_USE_ETL_FORMAT) && defined(ARDUINO)
namespace etl
{
    template <>
    struct formatter<String> : formatter<string_view>
    {
        template <typename OutputIt>
        OutputIt format(const String &value, format_context<OutputIt> &ctx)
        {
            const char *data = value.c_str();
            return formatter<string_view>::format(string_view(data != nullptr ? data : "", value.length()), ctx);
        }
    };
}
#elif defined(FMT_LOG_USE_STD_FORMAT) && defined(ARDUINO)
namespace std
{
    template <>
    struct formatter<String, char> : formatter<string_view, char>
    {
        template <typename FormatContext>
        auto format(const String &value, FormatContext &ctx) const -> decltype(ctx.out())
        {
            const char *data = value.c_str();
            return formatter<string_view, char>::format(string_view(data != nullptr ? data : "", value.length()), ctx);
        }
    };
}
#endif

namespace fmtlog
{
#if defined(FMT_LOG_USE_STD_FORMAT) || defined(FMT_LOG_USE_ETL_FORMAT)
    using memory_buf_t = internal::StackBuffer<FMT_LOG_BUFFER_SIZE>;
#else
    using memory_buf_t = fmt::basic_memory_buffer<char, FMT_LOG_BUFFER_SIZE>;
#endif

    namespace internal
    {
#if defined(FMT_LOG_USE_ETL_FORMAT)
        namespace backend
        {
            using etl::format_string;
            using etl::string_view;
            using etl::vformat_to;
            using OutputIt = std::back_insert_iterator<memory_buf_t>;
            using format_args = etl::format_args<OutputIt>;

            // ETL copies views into the store and borrows the store during formatting.
            template <typename... Args>
            auto make_format_args(const Args &...args) -> decltype(etl::make_format_args<OutputIt>(args...))
            {
                return etl::make_format_args<OutputIt>(args...);
            }
        }

        template <typename T>
        const T &prepareArg(const T &value)
        {
            return value;
        }

        inline etl::string_view prepareArg(const std::string &value)
        {
            return etl::string_view(value.data(), value.size());
        }

        inline const void *prepareArg(decltype(nullptr)) { return nullptr; }
#else
#if defined(FMT_LOG_USE_STD_FORMAT)
        namespace backend = std;
#else
        namespace backend = fmt;
#endif

        template <typename T>
        T &prepareArg(T &value)
        {
            return value;
        }

#if !defined(FMT_LOG_USE_STD_FORMAT) && defined(FMT_BUILTIN_TYPES) && !FMT_BUILTIN_TYPES
        // FmtLib with FMT_BUILTIN_TYPES 0 rejects const pointer objects.
        template <typename T>
        T *&prepareArg(T *const &value)
        {
            return const_cast<T *&>(value);
        }
#endif
#endif
    }

    using string_view_t = internal::backend::string_view;
    using format_args_t = internal::backend::format_args;

    template <typename... Args>
    using format_string_t = internal::backend::format_string<Args...>;

    // Excludes text types so they resolve to string_view_t; C++20 std::string_view still accepts nullptr_t.
    template <typename T>
    using enable_if_not_text_t = typename std::enable_if<
        !std::is_convertible<const T &, string_view_t>::value ||
            std::is_same<typename std::remove_cv<T>::type, decltype(nullptr)>::value,
        int>::type;

    inline string_view_t to_string_view(const memory_buf_t &buffer)
    {
        return string_view_t(buffer.data(), buffer.size());
    }

    inline void append(memory_buf_t &buffer, string_view_t text)
    {
        buffer.append(text.data(), text.data() + text.size());
    }

    template <typename... Args>
    auto make_format_args(Args &...args)
        -> decltype(internal::backend::make_format_args(internal::prepareArg(args)...))
    {
        return internal::backend::make_format_args(internal::prepareArg(args)...);
    }

    inline void vformat_to(memory_buf_t &buffer, string_view_t format, format_args_t args)
    {
        internal::backend::vformat_to(std::back_inserter(buffer), format, args);
    }

    template <typename... Args>
    void format_to(memory_buf_t &buffer, format_string_t<Args...> format, Args &&...args)
    {
        auto store = fmtlog::make_format_args(args...);
        fmtlog::vformat_to(buffer, format.get(), store);
    }
}
