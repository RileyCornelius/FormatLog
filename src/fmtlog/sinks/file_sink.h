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
#include <utility>
#include "../sink.h"

#ifndef FMT_LOG_FILE_APPEND_MODE
#if defined(ESP_PLATFORM)
#define FMT_LOG_FILE_APPEND_MODE FILE_APPEND
#else
#define FMT_LOG_FILE_APPEND_MODE FILE_WRITE
#endif
#endif

namespace fmtlog
{
    template <typename FileSystem>
    using FileOf = decltype(std::declval<FileSystem &>().open(static_cast<const char *>(nullptr), FMT_LOG_FILE_APPEND_MODE));

    template <typename FileSystem, typename Mutex = DefaultMutex>
    class FileSink : public BaseSink<Mutex>
    {
    public:
        // fs and path are borrowed and must outlive the sink. Does not open the file.
        FileSink(FileSystem &fs, const char *path, const Formatter &formatter = defaultFormatter());
        ~FileSink() override;

        // Opens path for append, creating it if needed. Call after fs.begin().
        bool open();
        void close();
        bool isOpen() const;

    protected:
        void writeImpl(string_view_t data) override;
        void flushImpl() override;

    private:
        FileSystem &_fs;
        const char *_path;
        FileOf<FileSystem> _file;
    };

} // namespace fmtlog
