#pragma once

#include <Arduino.h>
#include <mutex>
#include <utility>
#include "mutex_sink.h"

#ifndef FMT_LOG_FILE_APPEND_MODE
#define FMT_LOG_FILE_APPEND_MODE "a"
#endif

namespace fmtlog
{
    template <typename FileSystem>
    using FileOf = decltype(std::declval<FileSystem &>().open(static_cast<const char *>(nullptr), FMT_LOG_FILE_APPEND_MODE));

    template <typename FileSystem, typename Mutex = DefaultMutex>
    class FileSink : public MutexSink<Mutex>
    {
    public:
        FileSink(FileSystem &fs, const char *path, const Formatter &formatter = defaultFormatter())
            : MutexSink<Mutex>(formatter), _fs(fs), _path(path), _file() {}

        ~FileSink() override
        {
            close();
        }

        bool open()
        {
            std::lock_guard<Mutex> lock(this->_mutex);
            if (_file)
                return true;

            return _path && *_path && openFile();
        }

        void close()
        {
            std::lock_guard<Mutex> lock(this->_mutex);
            if (_file)
                _file.close();
        }

        bool isOpen() const
        {
            std::lock_guard<Mutex> lock(this->_mutex);
            return static_cast<bool>(_file);
        }

        void write(string_view_t data) override
        {
            std::lock_guard<Mutex> lock(this->_mutex);
            if (_file && data.size() != 0)
                _file.write(reinterpret_cast<const uint8_t *>(data.data()), data.size());
        }

        void flush() override
        {
            std::lock_guard<Mutex> lock(this->_mutex);
            if (_file)
                _file.flush();
        }

    protected:
        template <typename File>
        static auto isDirectory(File &file, int) -> decltype(file.isDirectory())
        {
            return file.isDirectory();
        }

        template <typename File>
        static bool isDirectory(File &, ...)
        {
            return false;
        }

        virtual bool openFile()
        {
            _file = _fs.open(_path, FMT_LOG_FILE_APPEND_MODE);
            if (_file && isDirectory(_file, 0))
                _file.close();
            return static_cast<bool>(_file);
        }

        FileSystem &_fs;
        const char *_path;
        FileOf<FileSystem> _file;
    };

} // namespace fmtlog
