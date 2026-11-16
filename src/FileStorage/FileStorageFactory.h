#pragma once

#include "Config/Settings.h"
#include "FileStorage/Sinks/IFileSink.h"
#include "FileStorage/FileSystem/FileManagerFactory.h"
#include "FileStorage/Sinks/RotatingFileSink.h"
#include "FileStorage/Sinks/SimpleFileSink.h"

namespace fmtlog
{

    template <typename TFileSystem, size_t BufferSize = LOG_FILE_MAX_BUFFER_SIZE>
    using RotatingFileStorage = RotatingFileSink<typename FileManagerFor<TFileSystem>::type, BufferSize>;

    template <typename TFileSystem>
    using SimpleFileStorage = SimpleFileSink<typename FileManagerFor<TFileSystem>::type>;

    /**
     * @tparam TFileSystem Filesystem type (SPIFFS, LittleFS, SD, SdFat)
     * @tparam BufferSize Size of the internal memory buffer (default = LOG_FILE_MAX_BUFFER_SIZE)
     * @param fs Reference to the file system
     * @param filePath Path to the log file
     * @param maxFiles Maximum number of rotated files to keep (eg. "3" keeps .1, .2, .3, main file). 0 keeps a single file
     * @param maxFileSize Maximum size of each log file before rotation
     * @param rotateOnInit Whether to rotate the existing log file on initialization
     * @return The rotating file sink
     */
    template <typename TFileSystem, size_t BufferSize = LOG_FILE_MAX_BUFFER_SIZE>
    RotatingFileStorage<TFileSystem, BufferSize> createRotatingFileStorage(TFileSystem &fs,
                                                                           const char *filePath = LOG_FILE_PATH,
                                                                           size_t maxFiles = LOG_FILE_MAX_FILES,
                                                                           size_t maxFileSize = LOG_FILE_MAX_SIZE,
                                                                           bool rotateOnInit = LOG_FILE_NEW_ON_BOOT)
    {
        return RotatingFileStorage<TFileSystem, BufferSize>(createFileManager(fs), filePath, maxFiles, maxFileSize, rotateOnInit);
    }

    /**
     * Factory function to create a simple file storage sink with no buffering or rotation.
     *
     * Writes are flushed directly to the filesystem on each call.
     *
     * @tparam TFileSystem Filesystem type (SPIFFS, LittleFS, SD, SdFat)
     * @param fs Reference to the file system
     * @param filePath Path to the log file
     * @return The simple file sink
     */
    template <typename TFileSystem>
    SimpleFileStorage<TFileSystem> createSimpleFileStorage(TFileSystem &fs,
                                                           const char *filePath = LOG_FILE_PATH)
    {
        return SimpleFileStorage<TFileSystem>(createFileManager(fs), filePath);
    }

} // namespace fmtlog
