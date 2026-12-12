# FormatLog v2: design context

Vocabulary, invariants, and rationale for the v2.0 rewrite. The headers are the source of truth for names and signatures; this file records what they must keep true and why.

The core targets C++11 with a standard library (libstdc++) and no framework headers. AVR (Uno, Mega, Nano) is out of scope.

## Glossary

| Term | Meaning |
|---|---|
| **Log call** | One `FMT_LOG_INFO(...)`, `LOG_INFO(...)`, or `logger.log(...)` invocation. |
| **Payload** | The user format string with its arguments applied. Formatted once per log call. |
| **Preamble** | Everything before the payload on a line: time, level, source location. |
| **Line** | Preamble + payload + `FMT_LOG_EOL`. |
| **LogMessage** | `level`, `time`, `source`, `payload` of one log call. `Logger` builds it; every sink reads it. |
| **Level** | Severity of a message, and threshold of a `Logger` or sink. Passes when `level != Level::Off && level >= threshold`. |
| **Active level** | Compile-time threshold `FMT_LOG_ACTIVE_LEVEL`. Macro calls below it compile to `((void)0)`. |
| **Flush level** | Messages at or above it make `Logger` flush every sink. |

## Flow of one log call

```text
FMT_LOG_INFO("x={}", x)
  -> Logger::log
       return unless shouldLog(level)
       format payload once into a stack buffer
       build LogMessage{level, now(), source, payload}
       for each sink passing sink.shouldLog: sink.log(message)
            -> BasicSink::log: formatter renders the line, then write(line)  [write locks]
       if level >= flush level: flush every sink
```

`FMT_LOG_PRINTLN` skips the levels, the `LogMessage`, and the formatter: it formats text + `FMT_LOG_EOL` once and calls `write()` on every sink.

## Decisions

1. **Framework-free core, explicit platform adapters.** `src/fmtlog/` depends only on C++11 and the format backend; the one exception is `<Arduino.h>` in `log_message.h` for `millis()`. Arduino, ESP-IDF, and FreeRTOS code lives in `sinks/` and `mutex.h`. Platform macros gate which adapters exist; nothing is attached automatically (`defaultLogger()` starts with no sinks; `FMT_LOG_ADD_SERIAL_SINK` is an explicit opt-in). Rejected: an architecture-selected default sink.
2. **Payload formatted once in `Logger`; each sink renders its own line.** Rejected: passing format arguments to each sink and re-formatting per sink.
3. **`Formatter` is a virtual seam with a `const`, stateless `format(message, dest)`.** Stateless lets many sinks share `defaultFormatter()` without locking. Writing straight into `memory_buf_t` avoids a separate buffer/appender layer. v2.0 ships only `PreambleFormatter`, configured by `PreambleOptions`; config macros only seed its default values. Line ending is the global `FMT_LOG_EOL`, not an option. Color is ANSI text the formatter writes. Rejected: color offsets stored in `LogMessage`.
4. **Sinks are three layers, split by header.** `Sink` (`sinks/sink.h`) is a non-templated pure interface, so `Logger` depends only on `sinks/sink.h` without pulling in `formatter.h` or `mutex.h`, stays non-templated, and lets a structured sink override `log()`. `BasicSink` (`sinks/basic_sink.h`) adds the borrowed formatter, level, and a default `log()` that formats then calls `write()`. `MutexSink<Mutex>` (`sinks/mutex_sink.h`) only owns `_mutex`; each concrete sink takes `std::lock_guard<Mutex>` in its own `write()`/`flush()`. `sink.h` re-exports all three for compatibility. This drops the old `write`/`writeImpl` and `flush`/`flushImpl` double indirection and keeps `MutexSink` a plain mixin.
5. **Everything is borrowed.** Callers own sinks and formatters; `Logger` holds `Sink *` in a fixed `std::array<…, FMT_LOG_MAX_SINKS>`. Formatter-taking constructors and `setFormatter()` delete rvalue overloads so temporaries are rejected.
6. **Mutex is a compile-time policy, auto-detected.** `FMT_LOG_MUTEX` defaults to `FreeRtosMutex` when FreeRTOS is detected, else `NullMutex`. Gotcha: arduino-pico ships a stub `FreeRTOS.h` that errors unless `__FREERTOS` is defined, so `ARDUINO_ARCH_RP2040` skips detection without it. `std::lock_guard` works without `_GLIBCXX_HAS_GTHREADS` on every targeted toolchain.
7. **Millisecond timestamps.** `now()` evaluates `FMT_LOG_NOW()`: `millis` under `ARDUINO`, `#error` elsewhere unless the user defines it. Rejected for v2.0: `<chrono>`/`std::tm` clocks and wall-clock calendar formatting.
8. **No logger tag or `LoggerOptions`.** `Logger` seeds from `FMT_LOG_LEVEL` and `FMT_LOG_FLUSH_LEVEL` and exposes setters.
9. **Format backend isolated in `common.h`.** `rileyc/FmtLib` by default; `FMT_LOG_USE_STD_FORMAT` switches to `std::format`, which needs C++20 `std::format_string` (P2508R1) and adds `std::formatter<String>` under `ARDUINO`. Nothing outside `common.h` names `fmt::` or `std::format` directly.
10. **Macros follow spdlog.** Native macros use `FMT_LOG_*`; `FMT_LOG_SHORT_MACROS` (default `1`) adds `LOG_*` aliases. Gotcha: arguments are evaluated even when the runtime level filters the call; only `FMT_LOG_ACTIVE_LEVEL` skips evaluation.
11. **Configuration is setup-time only.** `addSink()`, `removeSink()`, `setFormatter()`, and `setOptions()` are not synchronized with concurrent logging.
12. **Header-only, one config per build.** Users set `FMT_LOG_*` via `build_flags` or a wrapper header included before `<FormatLog.h>`. Every translation unit must see the same `FMT_LOG_*` definitions, or the build violates ODR.

## Deferred

Ask before implementing any item below.

- **Clock seam**: runtime/RTC `Clock` interface; skip `now()` when no sink renders time.
- **Error handling**: `ErrorHandler` callback across `-fno-exceptions` targets.
- **Runtime reconfiguration**: thread-safe `addSink()`, `removeSink()`, `setFormatter()`, `setOptions()`.
- **More formatters**: `%`-pattern `PatternFormatter` and custom user formatters (the `Formatter` seam already fits them).
- **FL-12. Keep recent logs in RAM.** Planned feature. Add a fixed-capacity `RingBufferSink` that copies the most recent lines. Let the application dump them in order to another sink after an error and clear the history. Specify how to handle long lines and wraparound. Release the buffer lock before calling the destination sink.
- **v1 utilities**: `FMT_LOG_ASSERT`, `FMT_LOG_CHECK`, panic handler, benchmark macros, stopwatch, rotating file sink.
- **Upstream `{fmt}`**: replace the `rileyc/FmtLib` fork once Arduino build-macro constraints are resolved.
