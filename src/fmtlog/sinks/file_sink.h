#pragma once

/**--------------------------------------------------------------------------------------
 * FileSink: appends lines to one file on an Arduino filesystem.
 *
 * Opt-in header, not included by FormatLog.h. Include your filesystem header first:
 *     #include <SD.h>
 *     #include <fmtlog/sinks/file_sink.h>
 *
 * FileSystem: any type whose open(path, mode) returns an Arduino File
 * (SD, LittleFS, SPIFFS).
 *-------------------------------------------------------------------------------------*/

#include <Arduino.h>
#include <mutex>
#include <utility>
#include "mutex_sink.h"

#ifndef FMT_LOG_FILE_APPEND_MODE
#if defined(ESP_PLATFORM)
#define FMT_LOG_FILE_APPEND_MODE FILE_APPEND
#elif defined(ARDUINO_ARCH_RP2040)
#define FMT_LOG_FILE_APPEND_MODE "a"
#else
#define FMT_LOG_FILE_APPEND_MODE "a"
#endif
#endif

namespace fmtlog
{
    template <typename FileSystem>
    using FileOf = decltype(std::declval<FileSystem &>().open(static_cast<const char *>(nullptr), FMT_LOG_FILE_APPEND_MODE));

    template <typename FileSystem, typename Mutex = DefaultMutex>
    class FileSink : public MutexSink<Mutex>
    {
    public:
        // fs and path are borrowed and must outlive the sink. Does not open the file.
        FileSink(FileSystem &fs, const char *path, const Formatter &formatter = defaultFormatter());
        FileSink(FileSystem &fs, const char *path, const Formatter &&) = delete;
        ~FileSink() override;

        // Opens path for append
        bool open();
        void close();
        bool isOpen() const;

        void write(string_view_t data) override;
        void flush() override;

    protected:
        using MutexSink<Mutex>::_mutex;

        void closeFile();

        FileSystem &_fs;
        const char *_path;
        FileOf<FileSystem> _file;
    };

    template <typename FileSystem, typename Mutex>
    FileSink<FileSystem, Mutex>::FileSink(FileSystem &fs, const char *path, const Formatter &formatter)
        : MutexSink<Mutex>(formatter), _fs(fs), _path(path), _file() {}

    template <typename FileSystem, typename Mutex>
    FileSink<FileSystem, Mutex>::~FileSink()
    {
        close();
    }

    template <typename FileSystem, typename Mutex>
    bool FileSink<FileSystem, Mutex>::open()
    {
        std::lock_guard<Mutex> lock(_mutex);
        closeFile();
        _file = _fs.open(_path, FMT_LOG_FILE_APPEND_MODE);
        return static_cast<bool>(_file);
    }

    template <typename FileSystem, typename Mutex>
    void FileSink<FileSystem, Mutex>::close()
    {
        std::lock_guard<Mutex> lock(_mutex);
        closeFile();
    }

    template <typename FileSystem, typename Mutex>
    bool FileSink<FileSystem, Mutex>::isOpen() const
    {
        std::lock_guard<Mutex> lock(_mutex);
        return static_cast<bool>(_file);
    }

    template <typename FileSystem, typename Mutex>
    void FileSink<FileSystem, Mutex>::write(string_view_t data)
    {
        std::lock_guard<Mutex> lock(_mutex);
        if (_file)
        {
            _file.write(reinterpret_cast<const uint8_t *>(data.data()), data.size());
        }
    }

    template <typename FileSystem, typename Mutex>
    void FileSink<FileSystem, Mutex>::flush()
    {
        std::lock_guard<Mutex> lock(_mutex);
        if (_file)
        {
            _file.flush();
        }
    }

    template <typename FileSystem, typename Mutex>
    void FileSink<FileSystem, Mutex>::closeFile()
    {
        if (_file)
        {
            _file.close();
        }
    }

} // namespace fmtlog
