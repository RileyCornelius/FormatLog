# Changelog

## [Unreleased]

### Added

- Define `FMT_LOG_USE_ETL_FORMAT` to use Embedded Template Library. FmtLib remains the default.
- `fmtlog::RotatingFileSink` rotates logs at a byte limit or when you call `rotate()`. Include `<fmtlog/sinks/rotating_file_sink.h>` after the filesystem header.

### Changed

- Calling `FileSink::open()` on an open file now returns `true` and keeps the current handle. Call `close()` first to reopen the file.
- All sinks now default to `fmtlog::NullMutex`, including on FreeRTOS. Set `FMT_LOG_DEFAULT_MUTEX` to `fmtlog::FreeRtosMutex` before including `FormatLog.h` to enable FreeRTOS locking.
- Use `fmtlog::PrintSinkT<Mutex>` or `fmtlog::IdfUartSinkT<Mutex>` to select a mutex for one sink.
- Rename `FMT_LOG_MUTEX` to `FMT_LOG_DEFAULT_MUTEX` and add Zephyr and CMSIS-RTOS2 mutexes. Platform checks only control which adapters are available.
- File storage no longer uses `std::shared_ptr`; the user owns the file sink (breaking):
  - `LOG_SET_FILE_STORAGE(fs, ...)` → `LOG_SET_FILE_STORAGE(sink)`: create the sink with `LOG_CREATE_ROTATING_FILE_STORAGE(fs, ...)` (e.g. as a global) and attach it
  - `setFileStorage` takes an `IFileSink &` and does not own it; keep the sink alive while attached. Attaching a new sink closes the previous one
  - `createRotatingFileStorage`, `createSimpleFileStorage` and `createFileManager` return by value
  - `RotatingFileSink<TFileManager, BufferSize>` and `SimpleFileSink<TFileManager>` hold their file manager by value
- Clarified `LOG_FILE_MAX_FILES` = 0 docs: the single log file is deleted and restarted at `LOG_FILE_MAX_SIZE`
- Document serial behavior with `LOG_LEVEL_DISABLE`, the `LOG_ASSERT_ENABLE` option, and file sink buffering and flushing

### Fixed

- A failed FreeRTOS mutex allocation or lock now stops execution before the sink can write.
- `FileSink` compiles on Raspberry Pi Pico with LittleFS: `FMT_LOG_FILE_APPEND_MODE` defaults to `"a"` on `ARDUINO_ARCH_RP2040`
- Write `ASSERT` failures to file storage if the file log level allows `ERROR`. Flush the file sink before the panic handler runs.
- Write `CHECK_OR_RETURN` and `CHECK_OR_RETURN_VALUE` failures to file storage if the file log level allows `WARN`
- `APPEND_COLOR` and `APPEND_RESET_COLOR` no longer include a trailing semicolon
- `DisableFormatLog.h` now also disables `LOG_PRINT_FILE` and `LOG_PRINTLN_FILE`
- `CHECK_OR_RETURN` and `CHECK_OR_RETURN_VALUE` wrapped in `do { } while (0)` so they are safe in unbraced `if`/`else` statements

## [0.7.0] - 2026-02-14

### Added

- `DisableFormatLog.h` — include after `FormatLog.h` in a `.cpp` to disable all log output macros in that file (assert/check macros remain active)
- `LOG_PRINT_FILE(format, ...)` and `LOG_PRINTLN_FILE(format, ...)` macros for writing formatted output directly to file storage

### Changed

- Replaced `FormatLog::printStorage(...)` with `FormatLog::printFile(...)` and `FormatLog::printlnFile(...)`
- Renamed storage API to file storage: 
  - `src/Storage/` → `src/FileStorage/`
  - `StorageFactory.h` → `FileStorageFactory.h`
  - `createRotatingStorage` → `createRotatingFileStorage`
  - `createSimpleStorage` → `createSimpleFileStorage`
- Compile-time macros:
  - `LOG_STORAGE_*` → `LOG_FILE_ENABLE`
  - `LOG_FILE_LEVEL`, `LOG_FILE_PATH`
  - `LOG_FILE_MAX_BUFFER_SIZE`, `LOG_FILE_MAX_SIZE`
  - `LOG_FILE_MAX_FILES`, `LOG_FILE_NEW_ON_BOOT`
  - `LOG_FILE_PREAMBLE_*`
- Runtime macros:
  - `LOG_SET_STORAGE` → `LOG_SET_FILE_STORAGE`
  - `LOG_SET_STORAGE_LOG_LEVEL` → `LOG_SET_FILE_LOG_LEVEL`
  - `LOG_GET_STORAGE_LOG_LEVEL` → `LOG_GET_FILE_LOG_LEVEL`
  - `LOG_FLUSH_STORAGE` → `LOG_FLUSH_FILE`
  - `LOG_CLOSE_STORAGE` → `LOG_CLOSE_FILE`
  - `LOG_SET_STORAGE_FILE_PATH` → `LOG_SET_FILE_PATH`
  - `LOG_GET_STORAGE_FILE_PATH` → `LOG_GET_FILE_PATH`
- FormatLog methods: 
  - `setStorage` → `setFileStorage`
  - `setStorageLogLevel` → `setFileLogLevel`
  - `getStorageLogLevel` → `getFileLogLevel`
  - `flushStorage` → `flushFile`
  - `closeStorage` → `closeFile`
  - `setStorageFilePath` → `setFilePath`
  - `getStorageFilePath` → `getFilePath`
- Removed pre-configured `FmtLog.h`; use project-local `Log.h` (including `FormatLog.h`) for defaults/configuration.
- Updated examples and README guidance to use project-local `FmtLog.h` as the configuration header name.
- Examples: `examples/storage` → `examples/file_storage`
- Tests: `test/test_storage` → `test/test_file_storage`

## [0.6.2] - 2026-02-06

### Changed

- Updated FmtLib dependency to 12.1.0
- `FmtLog.h` all settings now wrapped with `#ifndef` guards for overridability
- `FmtLog.h` default for `LOG_TIME` changed from `LOG_TIME_DISABLE` to `LOG_TIME_ENABLE` (milliseconds)
- `FmtLog.h` default for `LOG_STORAGE_MAX_FILE_SIZE` changed from 1024 to 102400
- `FmtLog.h` default for `LOG_STORAGE_NEW_FILE_ON_BOOT` changed from 0 to 1
- Updated preamble example to use `fmtlog` namespace
- Updated storage example default filesystem from LittleFS to SPIFFS

### Fixed

- Fixed `sprintf(timeFormat, "")` compiler warning in `Preamble.cpp`
- Fixed `LED_BUILTIN` undefined on some boards in assert example
- Renamed `panic` to `panicHandler` in assert example to avoid naming conflicts

## [0.6.1] - 2026-02-01

### Added

- `CHECK_OR_RETURN` and `CHECK_OR_RETURN_VALUE` macros for non-fatal condition checks that log and return
- `LOG_CHECK_FORMAT` compile-time setting for customizing CHECK output format
- `LOG_BENCHMARK()` macro for automatic scoped timing that logs elapsed time when the function returns
- `LOG_BENCHMARK_BEGIN(label)` / `LOG_BENCHMARK_END(label)` macros for timing named sections within a scope
- `LOG_STOPWATCH()` macro for manual stopwatch timing with `elapsedMs()` and `elapsedTime()`
- `Stopwatch` class for millisecond-precision timing
- `MicroStopwatch` class for microsecond-precision timing with `elapsedUs()`, `elapsedMs()`, and `elapsedTime()`
- `LOG_BENCHMARK_LOG` compile-time setting to configure which log macro benchmark output uses (default: `LOG_DEBUG`)
- `LOG_BENCHMARK_FORMAT` compile-time setting to customize benchmark output format
- `LOG_BENCHMARK_MICRO_BEGIN(label)` / `LOG_BENCHMARK_MICRO_END(label)` macros for microsecond-precision named sections
- `LOG_BENCHMARK_MICRO_FORMAT` compile-time setting to customize micro benchmark output format
- Benchmark example
- `LOG_PRINT_ENABLE` compile-time setting to disable `LOG_PRINT`/`LOG_PRINTLN` macros (default: 1)
- `SimpleFileSink` and `createSimpleStorage` factory for lightweight logging without buffering or rotation

### Changed

- `FmtLog.h` now lists all available settings with defaults and uses `#ifndef` guards for overridability
- `LOG_STORAGE_ENABLE` default changed to `0` (disabled by default)
- `LOG_PRINT`/`LOG_PRINTLN` macros now gated by `LOG_PRINT_ENABLE` instead of `LOG_LEVEL`
- Moved all library types into `fmtlog` namespace (FormatLog, SourceLocation, enums, storage classes, benchmark/stopwatch classes, preamble functions)
- Removed file extension from filename preamble (e.g. `main` instead of `main.cpp`)
- Fixed LittleFS test failures caused by open file descriptors during cleanup

## [0.6.0] - 2026-02-01

### Added

- File storage support with buffered writes and log rotation
- Modular architecture with interfaces (`IFileSink`, `IFileManager`)
- Auto-detection of filesystem type (LittleFS/SPIFFS vs SdFat) using SFINAE traits
- `RotatingFileSink` template class with configurable buffer size
- `Esp32FileManager` for LittleFS/SPIFFS filesystems
- `SdFatFileManager` for SdFat filesystems
- `createRotatingStorage` factory function for simplified storage setup
- `setPanicHandler` and `LOG_SET_PANIC_HANDLER` for runtime setting of panic hander
- Compile-time storage settings: `LOG_STORAGE_ENABLE`, `LOG_STORAGE_LEVEL`, `LOG_STORAGE_FILE_PATH`, `LOG_STORAGE_MAX_BUFFER_SIZE`, `LOG_STORAGE_MAX_FILE_SIZE`, `LOG_STORAGE_MAX_FILES`, `LOG_STORAGE_NEW_FILE_ON_BOOT`, `LOG_STORAGE_PREAMBLE_FORMAT`, `LOG_STORAGE_PREAMBLE_ARGS`
- Runtime storage macros: `LOG_SET_STORAGE`, `LOG_SET_STORAGE_LOG_LEVEL`, `LOG_GET_STORAGE_LOG_LEVEL`, `LOG_FLUSH_STORAGE`, `LOG_CLOSE_STORAGE`, `LOG_SET_STORAGE_FILE_PATH`, `LOG_GET_STORAGE_FILE_PATH`
- `printStorage` methods for writing directly to storage without log level filtering
- Serial and storage logging operate independently
- Storage unit tests
- Flush on assertion failure
- Global logger instance macro (`FmtLog`)

### Changed

- Refactored `FormatLog` class to use pointer for serial stream
- Reversed log level numbering (0-5 to 5-0) so higher values = higher severity
- Updated FmtLib dependency to 12.1.0
- `ASSERT_M` merged into `ASSERT`
- Renamed `LOG_HALT_FORMAT`/`LOG_HALT_FUNC` to `LOG_PANIC_FORMAT`/`LOG_PANIC_HANDLER`
- Updated examples

## [0.5.2] - 2025-10-08

### Changed

- Updated assert macro
- Updated examples

### Added

- Unit tests

## [0.5.1] - 2025-08-10

### Changed

- Updated library.json metadata

## [0.5.0] - 2025-08-10

### Added

- Initial public release
- Logging with fmtlib formatting (`LOG_TRACE`, `LOG_DEBUG`, `LOG_INFO`, `LOG_WARN`, `LOG_ERROR`, `LOG_FATAL`)
- Compile-time configuration via macros (`LOG_LEVEL`, `LOG_TIME`, `LOG_COLOR`, etc.)
- Static assert validation for configuration settings
- Customizable preamble with log level, timestamp, filename, and function name
- Local time support for timestamps
- `LOG_ASSERT` macro
- Print and println using fmtlib formatting
- `FmtLog.h` pre-configured include with sensible defaults
- Examples
