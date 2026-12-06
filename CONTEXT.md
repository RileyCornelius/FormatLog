# FormatLog v2: design context

The shared vocabulary, module seams, and agreed architecture for the FormatLog v2.0 rewrite. All core interfaces target C++11 with a standard library (libstdc++) and no framework headers required. AVR targets (Arduino Uno, Mega, Nano) are not supported.

## Glossary

| Term | Meaning |
|---|---|
| **Log call** | One `FMT_LOG_INFO(...)`, `LOG_INFO(...)`, or `logger.log(...)` invocation. |
| **Payload** | The user format string with its arguments applied. `Logger` formats the payload once per log call. |
| **LogMessage** | Record of one log call: `level`, `time`, `source`, and `payload`. `Logger` builds it and every `Sink` reads it. |
| **Timestamp** | Milliseconds since boot (`FMT_LOG_TIMESTAMP_TYPE`, default `uint32_t`) returned by `now()` via `FMT_LOG_NOW` (`millis()` under `ARDUINO`). |
| **Preamble** | Everything before the payload on a line: time, level, and source location. |
| **Line** | Preamble, payload, and `FMT_LOG_EOL`. |
| **Formatter** | Seam that appends one formatted line to a `memory_buf_t` from a `LogMessage`. One adapter in v2.0: `PreambleFormatter`. |
| **PreambleOptions** | Struct configuring `PreambleFormatter`. Macros only supply its default member values. |
| **Sink** | Non-templated abstract seam for log destinations. `Logger` borrows sinks in `std::array<Sink *, FMT_LOG_MAX_SINKS>`. |
| **BaseSink** | `BaseSink<Mutex>` helper inheriting `Sink`. Owns `Mutex` and locks `write()` and `flush()` via `std::lock_guard<Mutex>`. |
| **Logger** | Non-templated instantiable class. Filters by level, formats the payload once, stamps `now()`, and dispatches to its sinks. |
| **Default logger** | Singleton `Logger` returned by `defaultLogger()` and wrapped by the `FMT_LOG_*` and `LOG_*` macros. |
| **Mutex policy** | Template parameter `Mutex` on `BaseSink<Mutex>` providing `lock()` and `unlock()` for `std::lock_guard<Mutex>`. |
| **Format backend** | `rileyc/FmtLib` by default or C++20 `std::format` via `FMT_LOG_USE_STD_FORMAT`. Isolated inside `fmtlog/common.h`. |
| **Level** | Severity of a `LogMessage` and threshold of a `Logger` or `Sink`. A message passes when `message.level != Level::Off && message.level >= threshold`. |
| **Active level** | Compile-time threshold `FMT_LOG_ACTIVE_LEVEL`. Macro calls below it compile to `((void)0)`. |
| **Flush level** | Messages at or above it cause `Logger` to call `flush()` on every attached sink. |

## Flow of one log call

```text
FMT_LOG_INFO("x={}", x)   [or LOG_INFO when FMT_LOG_SHORT_MACROS == 1]
  -> FMT_LOG_CALL: logger.log(source, level, ...)
     -> Logger::log
          0. return if !shouldLog(level)
          1. format payload once into a stack memory_buf_t
          2. time = now()
          3. build LogMessage{level, time, source, payload}
          4. for each Sink: if sink.shouldLog(message.level): sink.log(message)
               -> Sink::log:
                    a. format line into a stack memory_buf_t via const Formatter
                    b. write(to_string_view(line))
                         -> BaseSink<Mutex>::write:
                              i. std::lock_guard<Mutex> lock(_mutex)
                              ii. writeImpl(data)
          5. if level >= flushLevel: every sink.flush()
```

Raw output flow:

```text
FMT_LOG_PRINTLN("x={}", x)
  -> Logger::println
       1. format text and append FMT_LOG_EOL into a stack memory_buf_t
       2. for each Sink: sink.write(to_string_view(buf))
            -> BaseSink<Mutex>::write:
                 a. std::lock_guard<Mutex> lock(_mutex)
                 b. writeImpl(text)
```

## Module map

All internal headers use `snake_case` filenames under lowercase folders `src/fmtlog/` and `src/fmtlog/sinks/`.

| Header | Module | Depends on framework? |
|---|---|---|
| `src/FormatLog.h` | Arduino library root forwarding header including `fmtlog/fmtlog.h` | forwards to `fmtlog/fmtlog.h` |
| `src/DisableFormatLog.h` | Per-file macro silencer for `FMT_LOG_*` and `LOG_*` output macros | no |
| `src/fmtlog/fmtlog.h` | Umbrella header, default logger, `FMT_LOG_*` macros, opt-out `LOG_*` aliases | pulls in platform sinks under `ARDUINO` or `ESP_PLATFORM` |
| `src/fmtlog/config.h` | Default `FMT_LOG_*` macros and `static_assert` validation | no |
| `src/fmtlog/common.h` | Format backend: `string_view_t`, `memory_buf_t`, `format_args_t`, `format_string_t`, `to_string_view`, `append`, `make_format_args`, `vformat_to`, `format_to`, Arduino `std::formatter<String>` | uses FmtLib's `fmt.h` or `<WString.h>` under `ARDUINO` |
| `src/fmtlog/stack_buffer.h` | `detail::StackBuffer<StackSize>` stack-first buffer with heap spill for `FMT_LOG_USE_STD_FORMAT` | no |
| `src/fmtlog/level.h` | `Level`, `LevelText`, `levelName` | no |
| `src/fmtlog/log_message.h` | `SourceLocation`, `Timestamp`, `FMT_LOG_TIMESTAMP_TYPE`, `FMT_LOG_NOW`, `now`, `LogMessage` | `<Arduino.h>` under `ARDUINO` for `millis()`; `#error` otherwise unless `FMT_LOG_NOW` is defined |
| `src/fmtlog/formatter.h` | `Formatter` seam, `TimeFormat`, `SourceFormat`, `PreambleOptions`, `PreambleFormatter`, `defaultFormatter` | no |
| `src/fmtlog/mutex.h` | `NullMutex`, `FreeRtosMutex`, `DefaultMutex` alias | FreeRTOS when detected |
| `src/fmtlog/sink.h` | `Sink` seam and `BaseSink<Mutex>` adapter helper | no |
| `src/fmtlog/logger.h` | `Logger` | no |
| `src/fmtlog/sinks/print_sink.h` | `PrintSink`, `PrintSinkSt`, `PrintSinkMt`, `PrintSinkWith<Mutex>` for any Arduino `Print` | Arduino |
| `src/fmtlog/sinks/idf_uart_sink.h` | `IdfUartSink`, `IdfUartSinkSt`, `IdfUartSinkMt`, `IdfUartSinkWith<Mutex>` for the ESP-IDF UART driver | ESP-IDF |
| `src/fmtlog/sinks/file_sink.h` | Opt-in `FileSink<FileSystem, Mutex>` adapter for Arduino filesystems | Arduino FS / SD |

The core under `src/fmtlog/` includes `<Arduino.h>` only in `log_message.h` under `ARDUINO` for `millis()`. Non-Arduino targets define `FMT_LOG_NOW` and implement custom sinks.

## Decisions

1. **Framework-agnostic C++11 core with separate platform adapters (no AVR).** Core headers depend only on C++11 with a C++ standard library and the format backend, so 8-bit AVR boards (Uno, Mega, Nano) are out of scope. Arduino, ESP-IDF, and FreeRTOS adapters sit behind explicit seams. Platform macros only control which adapters are available; nothing is attached automatically.
2. **Payload is formatted once in `Logger`, and each `Sink` renders its own line.** Rejected: passing format arguments down to each sink and re-formatting per sink.
3. **Virtual `Formatter` seam taking `memory_buf_t &dest` with `const format()`.** Signature is `virtual void format(const LogMessage &message, memory_buf_t &dest) const = 0;`. Keeping `format()` `const` and stateless lets multiple sinks share `defaultFormatter()` without locking. Taking `memory_buf_t &dest` directly avoids a separate `BufferBase` and `Appender` layer while `FMT_LOG_BUFFER_SIZE` is already build-wide. `PatternFormatter` and custom user formatters plug into this same seam later.
4. **`PreambleOptions` fields and global `FMT_LOG_EOL`.** `PreambleOptions` holds `TimeFormat time` (`None`, `Millis`, `HHMMSS`), `LevelText level` (`None`, `Letter`, `Short`, `Full`), `SourceFormat source` (`None`, `File`, `FileLine`, `FileLineFunction`), and `bool color`. Line ending is the global macro `FMT_LOG_EOL` rather than a struct field.
5. **Color is ANSI text written by `Formatter`.** Each sink can attach a `PreambleFormatter` with `color` on or off. Rejected: storing `colorRangeStart` and `colorRangeEnd` offsets in `LogMessage`.
6. **Millisecond `Timestamp` via `millis()` under `ARDUINO`.** `Timestamp` defaults to `uint32_t` (`FMT_LOG_TIMESTAMP_TYPE`) and `now()` evaluates `FMT_LOG_NOW()`, which defaults to `millis` under `ARDUINO` and triggers `#error` otherwise unless the user defines `FMT_LOG_NOW`. `PreambleFormatter` renders `[   1234]` for `TimeFormat::Millis` and `[HH:MM:SS]` for `TimeFormat::HHMMSS`. Rejected for v2.0: built-in `<chrono>`/`std::tm` clocks and wall-clock calendar formatting.
7. **No logger tag or `LoggerOptions` struct.** `LogMessage` has no `tag` field. `Logger` initializes directly from `FMT_LOG_LEVEL` and `FMT_LOG_FLUSH_LEVEL` and exposes `setLevel()` and `setFlushLevel()`.
8. **Two-layer `Sink` and `BaseSink<Mutex>` seam.** `Sink` is non-templated with virtual `log(const LogMessage &)` (defaulting to formatting via `Formatter` and delegating to `write()`), pure virtual `write(string_view_t)`, and pure virtual `flush()`, so `Logger` stays non-templated and future structured sinks can override `log()` directly while regular sinks do not need to. `BaseSink<Mutex>` inherits `Sink`, owns `Mutex`, and acquires `std::lock_guard<Mutex>` around protected `writeImpl(string_view_t)` and optional `flushImpl()`. Sinks borrow their `Formatter`; constructors and `setFormatter()` delete rvalue overloads so temporaries are rejected.
9. **Prototype sink adapters without a `Basic` prefix or C++11 empty angle brackets.** `detail::PrintSink<Mutex>` and `detail::IdfUartSink<Mutex>` expose non-templated `PrintSink` and `IdfUartSink` aliases bound to `DefaultMutex`, plus `*St`, `*Mt`, and `*With<Mutex>` aliases so C++11 callers write `fmtlog::PrintSink sink(Serial);` without `<>`. `FileSink<FileSystem, Mutex = DefaultMutex>` defaults its mutex directly because callers already pass `<FileSystem>`.
10. **Mutex auto-detection and `std::lock_guard<Mutex>`.** When FreeRTOS is detected (`ESP_PLATFORM` or `<FreeRTOS.h>` and `<semphr.h>`), `FMT_LOG_MUTEX` defaults to `FreeRtosMutex`. arduino-pico ships a stub `FreeRTOS.h` that errors unless `__FREERTOS` is defined, so `ARDUINO_ARCH_RP2040` skips detection without it. Otherwise it defaults to `NullMutex`. `FreeRtosMutex` uses `StaticSemaphore_t` when `configSUPPORT_STATIC_ALLOCATION` is enabled and falls back to `xSemaphoreCreateMutex()` otherwise. `BaseSink<Mutex>` uses `<mutex>`'s `std::lock_guard<Mutex>` directly, which is available outside `_GLIBCXX_HAS_GTHREADS` on all targeted non-AVR toolchains.
11. **Non-owning sink registration with explicit attachment.** Callers own sinks and `Logger` stores borrowed pointers in `std::array<Sink *, FMT_LOG_MAX_SINKS>`. `defaultLogger()` starts with no sinks. Under `ARDUINO`, `FMT_LOG_ADD_SERIAL_SINK(serial)` (`LOG_ADD_SERIAL_SINK`) attaches a library-owned static `PrintSink` per call site, for example after `Serial.begin(115200)`. Rejected: an architecture-selected default sink.
12. **Format backend isolated in `fmtlog/common.h` with `snake_case` std/fmt aliases.** Keeps `rileyc/FmtLib` as the default dependency. Both backends share a single `detail::backend` namespace alias (`std` or `fmt`) so aliases and formatting helpers are defined once. `FMT_LOG_USE_STD_FORMAT` requires C++20 `<format>` with `std::format_string` (P2508R1), uses `detail::StackBuffer<FMT_LOG_BUFFER_SIZE>` from `fmtlog/stack_buffer.h`, and adds `std::formatter<String>` under `ARDUINO`. `Logger` dispatches `string_view_t` payloads through private `dispatch` and type-erases formatted calls through private `logFormatted` and `writeFormatted` helpers.
13. **Macro prefixes and compile-time toggles.** All native macros use `FMT_LOG_*`. `FMT_LOG_SHORT_MACROS` defaults to `1` as a pure compile-time toggle that defines `LOG_*` aliases and has no runtime representation. `FMT_LOG_ACTIVE_LEVEL` strips disabled log calls at compile time. `FMT_LOG_PRINT_ENABLE` defaults to `1` and toggles `FMT_LOG_PRINT` and `FMT_LOG_PRINTLN` independently of log levels. `FMT_LOG_CALL` forwards straight to `Logger::log` like spdlog, so arguments are evaluated even when the runtime level filters the call; only `FMT_LOG_ACTIVE_LEVEL` skips them.
14. **Single-value overloads and `print`/`println`.** `Logger` provides spdlog-style formatted overloads (`template <typename... Args>`), `string_view_t` overloads, and single-value `const T &` overloads for `log()`, `trace()` through `critical()`, `print()`, and `println()`, plus zero-argument `println()` for blank lines. `log()` takes `(source, level, ...)` or `(level, ...)` like spdlog. A lone string argument prints verbatim. The same `trace()` through `critical()` and `log()` overloads exist as `fmtlog::` free functions on `defaultLogger()`. `print()` and `println()` ignore `Logger::_level` and `Sink::_level`.
15. **Setup-time configuration contract and `Level::Off` guard.** `addSink()`, `removeSink()`, `Sink::setFormatter()`, and `PreambleFormatter::setOptions()` are setup-time calls and are not synchronized with concurrent logging. We may revisit runtime reconfiguration safety later. `shouldLog(level)` always checks `level != Level::Off && level >= _level`.
16. **Naming conventions.** Internal filenames and `common.h` std/fmt aliases use `snake_case`. Library classes use `PascalCase`, methods use `camelCase`, and private or protected member variables use a leading underscore (`_member`).

### Build rule

FormatLog v2 is header-only so users can configure `FMT_LOG_*` defaults either via `build_flags` or in a shared project wrapper header (such as `log.h`) that sets `#define` values before `#include <FormatLog.h>`. Every translation unit in a build must see the same `FMT_LOG_*` definitions to avoid ODR mismatches.

## Deferred to later versions

- **Clock seam**: runtime or stateful RTC `Clock` interface and skipping `now()` when no sink formats timestamps.
- **Error handling**: `ErrorHandler` callback and error reporting across `-fno-exceptions` targets.
- **Runtime reconfiguration concurrency**: thread-safe `addSink()`, `removeSink()`, `setFormatter()`, and `setOptions()` while logging is active.
- **Additional formatters**: percent-sign `PatternFormatter` and custom user `Formatter` adapters.
- **v1 utilities**: `FMT_LOG_ASSERT`, `FMT_LOG_CHECK`, panic handler, benchmark macros, stopwatch utilities, rotating file sink, and backtrace ring buffer.
- **Format dependency**: switching from the `rileyc/FmtLib` fork to upstream `{fmt}` once Arduino build-macro constraints are resolved.
