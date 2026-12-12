#pragma once

#include <string>
#include "file_sink.h"

namespace fmtlog
{
    template <typename FileSystem, typename Mutex = DefaultMutex>
    class RotatingFileSink : public FileSink<FileSystem, Mutex>
    {
    public:
        RotatingFileSink(FileSystem &fs, const char *path, size_t maxSize, size_t maxFiles,
                         bool rotateOnInit = false, const Formatter &formatter = defaultFormatter())
            : FileSink<FileSystem, Mutex>(fs, path, formatter),
              _maxSize(maxSize),
              _maxFiles(maxFiles),
              _rotateOnInit(rotateOnInit) {}

        RotatingFileSink(FileSystem &fs, const char *path, size_t maxSize, size_t maxFiles,
                         const Formatter &formatter)
            : RotatingFileSink(fs, path, maxSize, maxFiles, false, formatter) {}

        RotatingFileSink(FileSystem &, const char *, size_t, size_t, bool, const Formatter &&) = delete;
        RotatingFileSink(FileSystem &, const char *, size_t, size_t, const Formatter &&) = delete;

        void write(string_view_t data) override
        {
            std::lock_guard<Mutex> lock(this->_mutex);
            if (!this->_file || data.size() == 0)
                return;

            if (shouldRotate(data.size()) && !startNewFile())
                return;

            writeToFile(data.data(), data.size());
        }

        virtual bool rotate()
        {
            std::lock_guard<Mutex> lock(this->_mutex);
            return this->_file && startNewFile();
        }

    protected:
        size_t maxSize() const { return _maxSize; }
        size_t currentSize() const { return _currentSize; }

        size_t writeToFile(const char *data, size_t size)
        {
            const size_t written = this->_file.write(reinterpret_cast<const uint8_t *>(data), size);
            _currentSize += written;
            return written;
        }
        bool shouldRotate(size_t bytes) const
        {
            // Keep an oversized record intact in an empty file.
            if (_maxSize == 0 || _currentSize == 0)
                return false;

            return _currentSize >= _maxSize || bytes > _maxSize - _currentSize;
        }

        bool openFile() override
        {
            if (!FileSink<FileSystem, Mutex>::openFile())
                return false;

            _currentSize = static_cast<size_t>(this->_file.size());
            if (!_initialized)
            {
                if (_rotateOnInit && _currentSize > 0)
                {
                    this->_file.close();
                    if (!archiveFile() || !FileSink<FileSystem, Mutex>::openFile())
                        return false;

                    _currentSize = static_cast<size_t>(this->_file.size());
                }
                _initialized = true;
            }
            return true;
        }

        std::string backupPath(size_t index) const
        {
            std::string path(this->_path);
            size_t dot = path.find_last_of('.');
            const size_t separator = path.find_last_of("/\\");
            const size_t name = separator == std::string::npos ? 0 : separator + 1;
            if (dot == std::string::npos || dot <= name)
                dot = path.size();

            path.insert(dot, "." + std::to_string(index));
            return path;
        }

        bool startNewFile()
        {
            this->_file.close();
            return archiveFile() && openFile();
        }

        bool archiveFile()
        {
            if (_maxFiles == 0)
                return this->_fs.remove(this->_path);

            // A failed rotation can leave a gap. Reuse it before discarding another backup.
            size_t index = 1;
            std::string target = backupPath(index);
            while (this->_fs.exists(target.c_str()))
            {
                if (index == _maxFiles)
                {
                    if (!this->_fs.remove(target.c_str()))
                        return false;
                    break;
                }
                target = backupPath(++index);
            }

            while (index > 1)
            {
                std::string source = backupPath(--index);
                if (!this->_fs.rename(source.c_str(), target.c_str()))
                    return false;

                target.swap(source);
            }

            return this->_fs.rename(this->_path, target.c_str());
        }

    private:
        size_t _maxSize;
        size_t _maxFiles;
        size_t _currentSize = 0;
        bool _rotateOnInit = false;
        bool _initialized = false;
    };

} // namespace fmtlog
