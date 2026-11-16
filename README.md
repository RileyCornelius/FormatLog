# FormatLog

> A modern logging library using {fmt} library for Arduino.

## Features

- **Modern Formatting**: Built-in support for [fmtlib](https://github.com/fmtlib/fmt)
- **Multiple Log Levels**: TRACE, DEBUG, INFO, WARN, ERROR with compile time and run time filtering
- **ANSI Color Support**: Configurable colored output for different log levels
- **Source Location**: Optional filename, line number, and function name logging
- **Flexible Timestamps**: Microseconds, milliseconds, or formatted time (HH:MM:SS:MS)
- **File Storage**: Buffered writes with automatic log rotation (LittleFS, SPIFFS, SD, SdFat)
- **Benchmarking**: Scoped and manual timing utilities with millisecond and microsecond precision
- **Asserts**: Debug assertions and condition checks
- **Buffer**: Buffer messages with configurable options
- **Type Safety**: Compile-time format string validation and type checking
- **Custom Preambles**: Fully customizable log message formatting

## Quick Start

### Basic Usage

```cpp
#include <Arduino.h>
#include "FormatLog.h"

void setup() {
    LOG_BEGIN(9600);
    LOG_INFO("Hello {}", "World!");
}

void loop() {
    LOG_DEBUG("millis: {}", millis());
    delay(1000);
}
```

## Configuration Options

FormatLog uses compile-time macros for configuration, ensuring zero overhead for disabled features.

### Default Settings

If no configuration is provided, FormatLog uses the following defaults:

```cpp
#define LOG_LEVEL LOG_LEVEL_TRACE              // Trace level and above
#define LOG_TIME LOG_TIME_DISABLE              // No timestamps
#define LOG_COLOR LOG_COLOR_DISABLE            // No color output
#define LOG_LEVEL_TEXT_FORMAT LOG_LEVEL_TEXT_FORMAT_SHORT  // 4 character level names
#define LOG_FILENAME LOG_FILENAME_ENABLE       // Filename only (no line/function)
#define LOG_STATIC_BUFFER_SIZE 128             // 128 byte static buffer
#define LOG_STREAM Serial                      // Default to Serial output
#define LOG_FILE_ENABLE 0                      // File storage disabled
#define LOG_PRINT_ENABLE 1                     // Print macros enabled
#define LOG_ASSERT_ENABLE 1                    // Assert and check macros enabled
```

These defaults provide a basic logging setup that works out of the box. You can override any of these settings by defining them before including `FormatLog.h`.

### Custom Configuration Example

The recommended way to use this library is to create a `FmtLog.h` file in your project and define all settings before including `FormatLog.h`. Then include `FmtLog.h` instead of `FormatLog.h` across your project.

```cpp
#pragma once

// Log level filtering
#define LOG_LEVEL LOG_LEVEL_TRACE

// Timestamps before logs
#define LOG_TIME LOG_TIME_HHHHMMSSMS

// Colors based on log level
#define LOG_COLOR LOG_COLOR_ENABLE

// Source location info
#define LOG_FILENAME LOG_FILENAME_LINENUMBER_FUNCTION_ENABLE

// Log level text length
#define LOG_LEVEL_TEXT_FORMAT LOG_LEVEL_TEXT_FORMAT_LETTER

// Size of buffer before dynamic memory is used
#define LOG_STATIC_BUFFER_SIZE 128

// Serial output
#define LOG_STREAM Serial

#include <FormatLog.h>
```

### Disable logs in a single file

To turn off all logging output in one `.cpp` file only, include `DisableFormatLog.h` **after** your usual log header. Log, print, file print, and benchmark macros in that file become no-ops; `ASSERT`, `CHECK_OR_RETURN`, and `CHECK_OR_RETURN_VALUE` stay active.

```cpp
#include "FmtLog.h"        // or FormatLog.h
#include "DisableFormatLog.h"

void noisyHelper() {
    LOG_DEBUG("skipped");  // no output
}
```

## Configuration Details

### Log Levels

```cpp
#define LOG_LEVEL LOG_LEVEL_DEBUG
```

Available levels (in order of severity):
- `LOG_LEVEL_TRACE` - Most verbose, includes all messages
- `LOG_LEVEL_DEBUG` - Debug information and above
- `LOG_LEVEL_INFO` - General information and above
- `LOG_LEVEL_WARN` - Warnings and errors only
- `LOG_LEVEL_ERROR` - Errors only
- `LOG_LEVEL_DISABLE` - Disable serial output from `LOG_TRACE` through `LOG_ERROR`

When `LOG_LEVEL` is `LOG_LEVEL_DISABLE`, `LOG_BEGIN`, `LOG_END`, and `LOG_FLUSH` do nothing. `LOG_PRINT` and `LOG_PRINTLN` can still write to serial when `LOG_PRINT_ENABLE` is `1`. Assertion and check failures can still write to serial when `LOG_ASSERT_ENABLE` is `1`. Set both options to `0` to disable all serial output from the logging macros.

### Timestamp Configuration

```cpp
#define LOG_TIME LOG_TIME_MILLIS
```

Options:
- `LOG_TIME_DISABLE` - No timestamps
- `LOG_TIME_ENABLE` - Alias for `LOG_TIME_MILLIS`
- `LOG_TIME_MICROS` - Microseconds since boot
- `LOG_TIME_MILLIS` - Milliseconds since boot
- `LOG_TIME_HHMMSSMS` - Time since boot format: `HH:MM:SS:MS`
- `LOG_TIME_HHHHMMSSMS` - Time since boot format: `HHHH:MM:SS:MS`
- `LOG_TIME_LOCALTIME` - System local time format: `YYYY-MM-DD HH:MM:SS:MS` can be overridden using `LOG_TIME_LOCALTIME_FORMAT`

### Level Text Format

```cpp
#define LOG_LEVEL_TEXT_FORMAT LOG_LEVEL_TEXT_FORMAT_SHORT
```

Options:
- `LOG_LEVEL_TEXT_FORMAT_LETTER` - Single letter: `[T]`, `[D]`, `[I]`, `[W]`, `[E]`
- `LOG_LEVEL_TEXT_FORMAT_SHORT` - Short: `[TRAC]`, `[DEBG]`, `[INFO]`, `[WARN]`, `[EROR]`
- `LOG_LEVEL_TEXT_FORMAT_FULL` - Full: `[TRACE]`, `[DEBUG]`, `[INFO]`, `[WARN]`, `[ERROR]`

### Color Support

```cpp
#define LOG_COLOR LOG_COLOR_ENABLE
```

Options:
- `LOG_COLOR_ENABLE`
- `LOG_COLOR_DISABLE`

Enables ANSI color codes:
- **TRACE**: Bright White
- **DEBUG**: Green
- **INFO**: Cyan
- **WARN**: Yellow
- **ERROR**: Red

> **PlatformIO**
>
> To see ANSI colors when using PlatformIO's serial monitor, add the following to your `platformio.ini`:
>
> ```ini
> monitor_filters = direct # Needed for colors in terminal
> ```

### File Information

```cpp
#define LOG_FILENAME LOG_FILENAME_LINENUMBER_FUNCTION_ENABLE
```

Options:
- `LOG_FILENAME_DISABLE` - No file information
- `LOG_FILENAME_ENABLE` - Filename only (without extension)
- `LOG_FILENAME_LINENUMBER_ENABLE` - Filename and line number
- `LOG_FILENAME_LINENUMBER_FUNCTION_ENABLE` - Filename, line number, and function name

### Buffer Size

```cpp
#define LOG_STATIC_BUFFER_SIZE 128
```

Sets the static buffer size for log messages. Messages shorter than this size use stack memory, while longer messages dynamically allocate memory as needed.

### Print Enable

```cpp
#define LOG_PRINT_ENABLE 0
```

Controls whether `LOG_PRINT` and `LOG_PRINTLN` macros are active. When disabled (`0`), all calls are compiled out completely. Enabled by default.

### Custom Preamble

You can fully customize the log message preamble by defining your own format string and arguments. This allows you to control exactly how timestamps, log levels, and file information appear in your logs.

```cpp
#define LOG_PREAMBLE_FORMAT "[{}][{}] "
#define LOG_PREAMBLE_ARGS(level, filename, linenumber, function) \
    fmtlog::logLevelText(level, LOG_LEVEL_TEXT_FORMAT), \
    fmtlog::formatFilename(filename, linenumber, function, LOG_FILENAME)
```

At compile time, the library expands your macro definitions into the actual formatting call:

```cpp
log(LogLevel level, char *filename, int linenumber, char *function){
// Your macro definitions expand to:
fmt::format_to(buffer, "[{}][{}] ",
    fmtlog::logLevelText(level, LOG_LEVEL_TEXT_FORMAT),
    fmtlog::formatFilename(filename, linenumber, function, LOG_FILENAME));
}
```

This gives you complete control over the log message structure while maintaining the performance benefits of compile-time configuration.

## File Storage

FormatLog supports writing logs to files with buffered writes and automatic log rotation. It works with LittleFS, SPIFFS, SD, FFat, and SdFat filesystems. The filesystem type is auto-detected. 

### File storage configuration

```cpp
#define LOG_FILE_ENABLE 0                          // Enable file storage (default: 0)
#define LOG_FILE_LEVEL LOG_LEVEL_WARN              // Minimum level for file (default: WARN)
#define LOG_FILE_PATH "/log.txt"                   // Log file path (default: "/log.txt")
#define LOG_FILE_MAX_BUFFER_SIZE 4096              // Write buffer size (default: 4096)
#define LOG_FILE_MAX_SIZE 102400                   // Max file size before rotation (default: 100KB)
#define LOG_FILE_MAX_FILES 3                       // Rotated backups to keep (default: 3, 0 = single file deleted and restarted at max size)
#define LOG_FILE_NEW_ON_BOOT 0                     // Rotate on first write (default: 0)
```

The rotating file sink flushes the buffer when the next write would exceed the buffer capacity. A write larger than the buffer goes directly to the file.

File storage has its own preamble that can be customized independently:

```cpp
#define LOG_FILE_PREAMBLE_FORMAT "[{}][{}] "
#define LOG_FILE_PREAMBLE_ARGS(level, filename, linenumber, function) ...
```

### File storage usage

You own the file sink. Create it with `LOG_CREATE_ROTATING_FILE_STORAGE`, keep it alive while the logger uses it (a global works; creating it does not touch the filesystem), and attach it with `LOG_SET_FILE_STORAGE`:

```cpp
#include <LittleFS.h>

auto logFile = LOG_CREATE_ROTATING_FILE_STORAGE(LittleFS); // Auto detect type (will work with any supported FS)

void setup() {
    LOG_BEGIN(115200);
    LittleFS.begin(true);
    LOG_SET_FILE_STORAGE(logFile);

    LOG_WARN("This goes to serial AND file storage");
    LOG_TRACE("This goes to serial only (below file level)");

    LOG_FLUSH_FILE();    // Flush buffer to file
    LOG_CLOSE_FILE();    // Close the file
}
```

`LOG_CREATE_ROTATING_FILE_STORAGE(fs, path, maxFiles, maxFileSize, rotateOnInit)` calls `fmtlog::createRotatingFileStorage` and defaults each argument to its `LOG_FILE_*` setting. To set the buffer size, call the function with it as the second template argument, e.g. `fmtlog::createRotatingFileStorage<decltype(LittleFS), 512>(LittleFS)`.

The logger does not own the sink, so keep it alive while it is attached. Attaching a new sink closes the previous one.

Supported filesystems:

```cpp
// LittleFS
auto logFile = LOG_CREATE_ROTATING_FILE_STORAGE(LittleFS);

// SPIFFS
auto logFile = LOG_CREATE_ROTATING_FILE_STORAGE(SPIFFS);

// SD
auto logFile = LOG_CREATE_ROTATING_FILE_STORAGE(SD);

// FFat
auto logFile = LOG_CREATE_ROTATING_FILE_STORAGE(FFat);

// SdFat
SdFat sd;
auto logFile = LOG_CREATE_ROTATING_FILE_STORAGE(sd);
```

### Simple file storage

For lightweight logging without buffering or rotation, use `LOG_CREATE_SIMPLE_FILE_STORAGE(fs, path)`. Each write goes straight to the filesystem and is flushed:

```cpp
#include <LittleFS.h>

auto logFile = LOG_CREATE_SIMPLE_FILE_STORAGE(LittleFS, "/log.txt");

void setup() {
    LOG_BEGIN(115200);
    LittleFS.begin(true);
    LOG_SET_FILE_STORAGE(logFile);
}
```

### Custom Sink

You can create a custom file sink by implementing the `IFileSink` interface:

```cpp
#include "FileStorage/Sinks/IFileSink.h"

class MyCustomSink : public fmtlog::IFileSink {
public:
    bool write(const char *data, size_t size) override { /* write data */ }
    void flush() override { /* flush to file */ }
    void close() override { /* release resources */ }
    void setFilePath(const char *path) override { /* update path */ }
    std::string getFilePath() const override { /* return current path */ }
};
```

`flush()` is called by `LOG_FLUSH_FILE()` and when an assertion fails.

Then pass it to the logger:

```cpp
MyCustomSink sink; // Global: must outlive its use by the logger

void setup() {
    LOG_SET_FILE_STORAGE(sink);
}
```

## Benchmarking

FormatLog includes built-in timing utilities for profiling code sections.

### Scoped Benchmark

Automatically logs elapsed time when the scope exits:

```cpp
void sensorRead() {
    LOG_BENCHMARK();          // Logs "[sensorRead] elapsed 150 ms" on return
    delay(150);
    LOG_INFO("Sensor value: {}", analogRead(5));
}
```

### Named Sections

Time specific sections within a function:

```cpp
void processData() {
    LOG_BENCHMARK_BEGIN(parse);
    delay(50);
    LOG_BENCHMARK_END(parse);     // Logs "[parse] elapsed 50 ms"

    LOG_BENCHMARK_BEGIN(transform);
    delay(75);
    LOG_BENCHMARK_END(transform); // Logs "[transform] elapsed 75 ms"
}
```

### Microsecond Precision

For timing fast operations:

```cpp
void fastOperation() {
    LOG_BENCHMARK_MICRO_BEGIN(compute);
    delayMicroseconds(200);
    LOG_BENCHMARK_MICRO_END(compute); // Logs "[compute] elapsed 200 us"
}
```

### Stopwatch

Manual stopwatch for custom timing:

```cpp
void calibrate() {
    auto sw = LOG_CREATE_STOPWATCH();

    delay(100);
    LOG_INFO("time: {} ms", sw.elapsedMs());

    delay(200);
    LOG_INFO("time: {}", sw.elapsedTime()); // HH:MM:SS:MS format
}
```

A `MicroStopwatch` class is also available for microsecond precision with `elapsedUs()`, `elapsedMs()`, and `elapsedTime()` (HH:MM:SS:mmm:uuu format).

### Benchmark Configuration

```cpp
#define LOG_BENCHMARK_LOG LOG_DEBUG                    // Log macro for benchmark output (default: LOG_DEBUG)
#define LOG_BENCHMARK_FORMAT "[{}] elapsed {} ms"      // Format for ms benchmarks
#define LOG_BENCHMARK_MICRO_FORMAT "[{}] elapsed {} us" // Format for us benchmarks
```

## API Reference

### Global Logger Instance

The `FmtLog` macro provides direct access to the singleton logger instance. This allows you to call logger methods directly:

```cpp
FmtLog.setLogLevel(fmtlog::LogLevel::DEBUG);
FmtLog.println("value: {}", value);
FmtLog.flush();
```

### Logging Macros

```cpp
LOG_TRACE(format, ...)   // Trace level messages
LOG_DEBUG(format, ...)   // Debug level messages
LOG_INFO(format, ...)    // Info level messages
LOG_WARN(format, ...)    // Warning level messages
LOG_ERROR(format, ...)   // Error level messages
```

### Utility Macros

```cpp
LOG_BEGIN(baud)          // Initialize serial communication
LOG_END()                // End serial communication
LOG_PRINT(format, ...)   // Print using fmtlib without newline
LOG_PRINTLN(format, ...) // Print using fmtlib with newline
LOG_FLUSH()              // Flush serial output buffer
LOG_SET_LOG_LEVEL(level) // Change log level at runtime
LOG_GET_LOG_LEVEL()      // Get current log level
```

### Assertion Macros

```cpp
ASSERT(condition)                     // Assert with automatic message
ASSERT(condition, message)            // Assert with custom message
LOG_SET_PANIC_HANDLER(handler)        // Set callback function called when assert fails
```

By default, `LOG_ASSERT_ENABLE` is `1`. When an assertion fails, FormatLog writes the error to serial. It also writes the error to the file sink if a sink is installed and its log level allows `ERROR`. FormatLog flushes serial and any installed file sink before it calls the panic handler. You can set a custom panic handler.

```cpp
void customPanic() {
    while(true) {
        digitalWrite(RED_LED, !digitalRead(RED_LED));
        delay(1000);
    }
}

// Set at compile time
#define LOG_PANIC_HANDLER customPanic

// Or set at runtime
LOG_SET_PANIC_HANDLER(customPanic);
```

### Check Macros

If a condition is false, the check macro logs a warning before it returns from the calling function. FormatLog writes the warning to serial and to any file sink with a log level that allows `WARN`.

```cpp
CHECK_OR_RETURN(condition)                // Log and return void
CHECK_OR_RETURN(condition, message)       // Log with message and return void
CHECK_OR_RETURN_VALUE(condition, value)   // Log and return a value
CHECK_OR_RETURN_VALUE(condition, value, message) // Log with message and return a value
```

```cpp
int divide(int a, int b) {
    CHECK_OR_RETURN_VALUE(b != 0, -1, "Division by zero");
    return a / b;
}

void connectToSensor(int pin) {
    CHECK_OR_RETURN(pin >= 0, "Invalid pin number");
    LOG_INFO("Connected to sensor on pin {}", pin);
}
```

When assertions are disabled (`LOG_ASSERT_ENABLE 0`), `CHECK_OR_RETURN` and `CHECK_OR_RETURN_VALUE` still perform the condition check and return, but skip the log output.

### File storage macros

```cpp
LOG_CREATE_ROTATING_FILE_STORAGE(fs) // Create a rotating file sink for a filesystem
LOG_CREATE_SIMPLE_FILE_STORAGE(fs)   // Create an unbuffered, non-rotating file sink
LOG_SET_FILE_STORAGE(sink)           // Attach a file sink you own
LOG_SET_FILE_LOG_LEVEL(level)        // Change file log level at runtime
LOG_GET_FILE_LOG_LEVEL()             // Get current file log level
LOG_FLUSH_FILE()                     // Flush buffer to file
LOG_CLOSE_FILE()                     // Close the log file
LOG_SET_FILE_PATH(path)              // Change the log file path
LOG_GET_FILE_PATH()                  // Get the current log file path
LOG_PRINT_FILE(format, ...)          // Write formatted text to file (no newline)
LOG_PRINTLN_FILE(format, ...)        // Write formatted text to file with newline
```

## Dependencies

### Required
- Arduino Framework
- STL
- [FmtLib](https://github.com/RileyCornelius/fmt-arduino)

### Format String Reference

FormatLog uses [{fmt}](https://github.com/fmtlib/fmt) for modern C++ formatting. Here are common formatting patterns:

**Quick Reference**: [fmtlib cheat sheet](https://hackingcpp.com/cpp/libs/fmt.png)

#### Basic Formatting
```cpp
LOG_INFO("Hello {}", "World");           // String substitution
LOG_INFO("Number: {}", 42);              // Integer
LOG_INFO("Float: {:.2f}", 3.14159);      // Float with 2 decimal places
LOG_INFO("Hex: 0x{:X}", 255);            // Hexadecimal (uppercase)
LOG_INFO("Binary: {:b}", 15);            // Binary representation
```

#### Alignment and Width
```cpp
LOG_INFO("Left: '{:<10}'", "text");      // Left-aligned, width 10
LOG_INFO("Right: '{:>10}'", "text");     // Right-aligned, width 10
LOG_INFO("Center: '{:^10}'", "text");    // Center-aligned, width 10
LOG_INFO("Zero-pad: '{:05d}'", 42);      // Zero-padded numbers
```

## Examples

### [Basic Example](examples/basic/)
Simple logging setup with default configuration.

### [Custom Configuration](examples/advanced/)
Advanced configuration with runtime log level changes and STL container formatting.

### [Preamble Example](examples/preamble/)
Demonstrates customizing the log preamble and formatting.

### [Assert Example](examples/assert/)
Assertions, check macros, and custom panic handlers.

### [File storage example](examples/file_storage/)
File storage with LittleFS, SPIFFS, SD, and SdFat.

### [Benchmark Example](examples/benchmark/)
Scoped benchmarks, named sections, microsecond timing, and stopwatch usage.
