#pragma once

#include <array>
#include <cstring>
#include "rotating_file_sink.h"

#ifndef FMT_LOG_FILE_BUFFER_SIZE
#define FMT_LOG_FILE_BUFFER_SIZE 4096
#endif

namespace fmtlog
{
    template <typename FileSystem, size_t BufferSize = FMT_LOG_FILE_BUFFER_SIZE, typename Mutex = DefaultMutex>
    class RotatingBufferFileSink : public RotatingFileSink<FileSystem, Mutex>
    {
        static_assert(BufferSize > 0, "RotatingBufferFileSink BufferSize must be greater than 0");

    public:
        RotatingBufferFileSink(FileSystem &fs, const char *path, size_t maxSize, size_t maxFiles,
                               bool rotateOnInit = false, const Formatter &formatter = defaultFormatter())
            : RotatingFileSink<FileSystem, Mutex>(fs, path, maxSize, maxFiles, rotateOnInit, formatter) {}

        RotatingBufferFileSink(FileSystem &fs, const char *path, size_t maxSize, size_t maxFiles,
                               const Formatter &formatter)
            : RotatingBufferFileSink(fs, path, maxSize, maxFiles, false, formatter) {}

        RotatingBufferFileSink(FileSystem &, const char *, size_t, size_t, bool, const Formatter &&) = delete;
        RotatingBufferFileSink(FileSystem &, const char *, size_t, size_t, const Formatter &&) = delete;

        ~RotatingBufferFileSink() override
        {
            close();
        }

        void write(string_view_t data) override
        {
            std::lock_guard<Mutex> lock(this->_mutex);
            if (!this->_file || data.size() == 0)
                return;

            if (this->shouldRotate(data.size(), _buffered))
            {
                drainBuffer();
                if (!this->startNewFile())
                    return;
            }

            if (data.size() >= BufferSize)
            {
                drainBuffer();
                this->writeToFile(data.data(), data.size());
                this->_file.flush();
                return;
            }

            if (data.size() > BufferSize - _buffered)
                flushBuffer();

            std::memcpy(_buffer.data() + _buffered, data.data(), data.size());
            _buffered += data.size();
            if (_buffered == BufferSize)
                flushBuffer();
        }

        void flush() override
        {
            std::lock_guard<Mutex> lock(this->_mutex);
            if (!this->_file)
                return;

            flushBuffer();
        }

        void close() override
        {
            std::lock_guard<Mutex> lock(this->_mutex);
            if (!this->_file)
                return;

            drainBuffer();
            this->_file.close();
        }

        bool rotate() override
        {
            std::lock_guard<Mutex> lock(this->_mutex);
            if (!this->_file)
                return false;

            drainBuffer();
            return this->startNewFile();
        }

    protected:
        void flushBuffer()
        {
            drainBuffer();
            this->_file.flush();
        }

        void drainBuffer()
        {
            size_t offset = 0;
            while (offset < _buffered)
            {
                const size_t written = this->writeToFile(_buffer.data() + offset, _buffered - offset);
                if (written == 0)
                    break;
                offset += written;
            }
            _buffered = 0;
        }

    private:
        std::array<char, BufferSize> _buffer;
        size_t _buffered = 0;
    };

} // namespace fmtlog
