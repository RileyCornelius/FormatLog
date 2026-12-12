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

1. **Framework-free core, explicit platform adapters.** The core uses C++11 and the format backend. The Arduino clock in `log_message.h` uses `millis()`. Platform code lives in `sinks/` and `mutexes/`. The default logger starts with no sinks. Use `FMT_LOG_ADD_SERIAL_SINK` to attach a serial port.
2. **Payload formatted once in `Logger`; each sink renders its own line.** Rejected: passing format arguments to each sink and re-formatting per sink.
3. **`Formatter` is a virtual seam with a `const`, stateless `format(message, dest)`.** Stateless lets many sinks share `defaultFormatter()` without locking. Writing straight into `memory_buf_t` avoids a separate buffer/appender layer. v2.0 ships only `PreambleFormatter`, configured by `PreambleOptions`; config macros only seed its default values. Line ending is the global `FMT_LOG_EOL`, not an option. Color is ANSI text the formatter writes. Rejected: color offsets stored in `LogMessage`.
4. **Sinks are three layers, split by header.** `Sink` (`sinks/sink.h`) is a non-templated pure interface, so `Logger` depends only on `sinks/sink.h` without pulling in `formatter.h` or `mutex.h`, stays non-templated, and lets a structured sink override `log()`. `BasicSink` (`sinks/basic_sink.h`) adds the borrowed formatter, level, and a default `log()` that formats then calls `write()`. `MutexSink<Mutex>` (`sinks/mutex_sink.h`) only owns `_mutex`; each concrete sink takes `std::lock_guard<Mutex>` in its own `write()`/`flush()`. `sink.h` re-exports all three for compatibility. This drops the old `write`/`writeImpl` and `flush`/`flushImpl` double indirection and keeps `MutexSink` a plain mixin.
5. **Everything is borrowed.** Callers own sinks and formatters; `Logger` holds `Sink *` in a fixed `std::array<…, FMT_LOG_MAX_SINKS>`. Formatter-taking constructors and `setFormatter()` delete rvalue overloads so temporaries are rejected.
6. **Each sink owns its mutex.** The default is `fmtlog::NullMutex` on every platform. Set `FMT_LOG_DEFAULT_MUTEX` to select a different type for the application. The type must have a default constructor and supply `lock()` and `unlock()`. Keep the same default in every translation unit.
7. **Millisecond timestamps.** `now()` evaluates `FMT_LOG_NOW()`: `millis` under `ARDUINO`, `#error` elsewhere unless the user defines it. Rejected for v2.0: `<chrono>`/`std::tm` clocks and wall-clock calendar formatting.
8. **No logger tag or `LoggerOptions`.** `Logger` seeds from `FMT_LOG_LEVEL` and `FMT_LOG_FLUSH_LEVEL` and exposes setters.
9. **Format backend isolated in `common.h`.** `rileyc/FmtLib` by default; `FMT_LOG_USE_STD_FORMAT` switches to `std::format`, which needs C++20 `std::format_string` (P2508R1) and adds `std::formatter<String>` under `ARDUINO`. Nothing outside `common.h` names `fmt::` or `std::format` directly.
10. **Macros follow spdlog.** Native macros use `FMT_LOG_*`; `FMT_LOG_SHORT_MACROS` (default `1`) adds `LOG_*` aliases. Gotcha: arguments are evaluated even when the runtime level filters the call; only `FMT_LOG_ACTIVE_LEVEL` skips evaluation. `FMT_LOG_ACTIVE_LEVEL` and `FMT_LOG_PRINT_ENABLE` are independent. When both are off (`FMT_LOG_ACTIVE_LEVEL == FMT_LOG_LEVEL_OFF` and `FMT_LOG_PRINT_ENABLE == 0`), default-logger control macros also become no-ops (`FMT_LOG_ADD_*`/`FMT_LOG_REMOVE_*` return `false`, `FMT_LOG_GET_*` return `Level::Off`, `FMT_LOG_SET_*`/`FMT_LOG_FLUSH` expand to `((void)0)`), giving zero flash and RAM overhead for macro-only code. Direct C++ calls (`fmtlog::info()`, `Logger`, user-constructed sinks) remain active and must not be mixed with control macros while both switches are off.
11. **Configuration is setup-time only.** `addSink()`, `removeSink()`, `setFormatter()`, and `setOptions()` are not synchronized with concurrent logging.
12. **Header-only, one config per build.** Users set `FMT_LOG_*` via `build_flags` or a wrapper header included before `<FormatLog.h>`. Every translation unit must see the same `FMT_LOG_*` definitions, or the build violates ODR.

## Sink mutexes

`NullMutex` provides no locking. If multiple tasks use the same sink, select a mutex in a shared header before you include `FormatLog.h`.

```cpp
#define FMT_LOG_DEFAULT_MUTEX fmtlog::FreeRtosMutex
#include <FormatLog.h>
```

Platform checks make the following types available. They never change the default. If the platform is unknown or the compiler lacks `__has_include`, include the adapter header before `FormatLog.h`. A request for an unavailable type fails at compile time.

| Mutex type | Platform check | Adapter header |
|---|---|---|
| `fmtlog::FreeRtosMutex` | ESP-IDF, Arduino-Pico with FreeRTOS, Adafruit nRF52, or a prior include of `FreeRTOS.h` | `fmtlog/mutexes/freertos_mutex.h` |
| `fmtlog::ZephyrMutex` | `__ZEPHYR__` | `fmtlog/mutexes/zephyr_mutex.h` |
| `fmtlog::CmsisMutex` | `RTE_CMSIS_RTOS2` or a prior include of `cmsis_os2.h` | `fmtlog/mutexes/cmsis_mutex.h` |

`PrintSink` and `IdfUartSink` use `DefaultMutex`. To select a mutex for one sink, use `fmtlog::PrintSinkT<Mutex>`, `fmtlog::IdfUartSinkT<Mutex>`, or `fmtlog::FileSink<FileSystem, Mutex>`. For example, `fmtlog::PrintSinkT<fmtlog::FreeRtosMutex> sharedSerial(Serial);` leaves the default unchanged.

Share one sink between tasks that use the same port. Use RTOS mutexes only in task context. Construct CMSIS sinks after `osKernelInitialize()`. FreeRTOS requires `configUSE_MUTEXES=1` and uses static allocation when available. If a kernel call reports a mutex failure, the adapter calls `std::abort()`. This prevents a write after a failed lock.

## File sinks

Include the filesystem header first. Use `<fmtlog/sinks/file_sink.h>` for a single file, `<fmtlog/sinks/rotating_file_sink.h>` for automatic rotation, or `<fmtlog/sinks/rotating_buffer_file_sink.h>` for RAM-buffered rotation (`BufferSize` defaults to `FMT_LOG_FILE_BUFFER_SIZE`, 4096 bytes).

```cpp
// Mount LittleFS before calling open().
fmtlog::RotatingFileSink<fs::FS> logFile(LittleFS, "/log.txt", 16384, 3);
```

`RotatingFileSink<FileSystem, Mutex>` derives from `FileSink<FileSystem, Mutex>`, and `RotatingBufferFileSink<FileSystem, BufferSize, Mutex>` derives from `RotatingFileSink<FileSystem, Mutex>`. All file sinks borrow the filesystem and path. Keep the path valid and unchanged for the lifetime of the sink. Use one sink per file. Writes are ignored while closed. Calling `open()` twice keeps the same handle. Call `close()` before unmounting the filesystem; `RotatingBufferFileSink` drains its RAM buffer on `flush()`, `close()`, destruction, rotation, and when the buffer fills. If `FMT_LOG_COLOR` is enabled globally, pass a `PreambleFormatter` with `color = false` to file sinks to keep ANSI codes out of log files.

The rotating sink reads the file size on open and counts bytes accepted by each write. It holds the same mutex across the size check, rotation and write. Both file sinks open files through `FileTraits<FileSystem>::openAppend()`, defaulting to string mode `"a"` (such as ESP32/RP2040 `fs::FS`). Include `<fmtlog/sinks/sdfat_traits.h>` for `SdFat`, `SdFat32`, `SdExFat`, and `SdFs`, or specialize `FileTraits` for a custom filesystem. The filesystem must support `exists()`, `remove()` and `rename()`. The file must support `size()`. If the file type provides `isDirectory()`, `FileSink::open()` rejects directories at the log path.

- `maxSize` is the byte limit. The sink rotates before a write would exceed the limit. A single oversized write goes into an empty file. Set the limit to zero for manual rotation only.
- `maxFiles` counts backups. The example keeps `/log.txt` and up to three backups. The newest is `/log.1.txt`. The sink reuses the first free slot after an interrupted rotation. It removes the oldest backup only when all slots are full. With zero backups, rotation deletes and recreates the active file.
- `rotateOnInit` (default `false`) archives an existing non-empty log file on the first successful `open()` and opens a fresh active file. Missing or empty files are not archived, and subsequent `close()`/`open()` calls append normally.
- `rotate()` returns `false` if the file is closed or rotation fails. A failed remove, rename or reopen leaves the sink closed. Earlier renames can remain in effect. Automatic rotation drops the triggering write on failure. Check `isOpen()` and call `open()` to resume.

## Deferred

Ask before implementing any item below.

- **Clock seam**: runtime/RTC `Clock` interface; skip `now()` when no sink renders time.
- **Error handling**: `ErrorHandler` callback across `-fno-exceptions` targets.
- **Runtime reconfiguration**: thread-safe `addSink()`, `removeSink()`, `setFormatter()`, `setOptions()`.
- **More formatters**: `%`-pattern `PatternFormatter` and custom user formatters (the `Formatter` seam already fits them).
- **FL-12. Keep recent logs in RAM.** Planned feature. Add a fixed-capacity `RingBufferSink` that copies the most recent lines. Let the application dump them in order to another sink after an error and clear the history. Specify how to handle long lines and wraparound. Release the buffer lock before calling the destination sink.
- **v1 utilities**: `FMT_LOG_ASSERT`, `FMT_LOG_CHECK`, panic handler, benchmark macros, stopwatch.
- **Upstream `{fmt}`**: replace the `rileyc/FmtLib` fork once Arduino build-macro constraints are resolved.
