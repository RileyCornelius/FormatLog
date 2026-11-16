#pragma once

#include <string>
#include <utility>
#include <fmt.h>
#include "Config/Settings.h"
#include "FileStorage/Sinks/IFileSink.h"

namespace fmtlog
{

template <typename TFileManager, size_t BufferSize = LOG_FILE_MAX_BUFFER_SIZE>
class RotatingFileSink : public IFileSink
{
private:
    fmt::basic_memory_buffer<char, BufferSize> _buffer;
    TFileManager _fileManager;
    std::string _filePath;
    std::string _baseName;
    std::string _extension;
    size_t _maxFiles;
    size_t _maxFileSize;
    size_t _currentSize;
    bool _rotateOnInit;
    bool _initialized;

    void parseFilePath()
    {
        size_t dotPos = _filePath.find_last_of('.');
        size_t slashPos = _filePath.find_last_of("/\\");

        bool hasExt = dotPos != std::string::npos && (slashPos == std::string::npos || dotPos > slashPos);
        _baseName = hasExt ? _filePath.substr(0, dotPos) : _filePath;
        _extension = hasExt ? _filePath.substr(dotPos) : "";
    }

    std::string createFilePath(size_t index) const
    {
        if (index == 0)
            return _filePath;
        return fmt::format("{}.{}{}", _baseName, index, _extension);
    }

    bool ensureOpen()
    {
        if (_fileManager.isOpen())
            return true;
        return _fileManager.open(_filePath.c_str());
    }

    void initFile()
    {
        if (_initialized)
            return;

        if (_fileManager.exists(_filePath.c_str()))
        {
            if (_rotateOnInit)
            {
                rotate();
            }
            else if (ensureOpen())
            {
                _currentSize = _fileManager.size();
            }
        }

        _initialized = true;
    }

    void writeBufferToFile()
    {
        if (_buffer.size() == 0)
            return;

        if (!ensureOpen())
        {
            _buffer.clear();
            return;
        }

        size_t written = _fileManager.write(_buffer.data(), _buffer.size());
        _fileManager.flush();
        _currentSize += written;
        _buffer.clear();
    }

public:
    explicit RotatingFileSink(TFileManager fileManager,
                              const char *path = LOG_FILE_PATH,
                              size_t maxFiles = LOG_FILE_MAX_FILES,
                              size_t maxFileSize = LOG_FILE_MAX_SIZE,
                              bool rotateOnInit = LOG_FILE_NEW_ON_BOOT)
        : _fileManager(std::move(fileManager)),
          _filePath(path),
          _maxFiles(maxFiles),
          _maxFileSize(maxFileSize),
          _currentSize(0),
          _rotateOnInit(rotateOnInit),
          _initialized(false)
    {
        parseFilePath();
    }

    // fmt leaves an inline buffer's content in the source; clear it so the source's destructor writes nothing.
    RotatingFileSink(RotatingFileSink &&other)
        : _buffer(std::move(other._buffer)),
          _fileManager(std::move(other._fileManager)),
          _filePath(std::move(other._filePath)),
          _baseName(std::move(other._baseName)),
          _extension(std::move(other._extension)),
          _maxFiles(other._maxFiles),
          _maxFileSize(other._maxFileSize),
          _currentSize(other._currentSize),
          _rotateOnInit(other._rotateOnInit),
          _initialized(other._initialized)
    {
        other._buffer.clear();
    }

    ~RotatingFileSink() override
    {
        close();
    }

    void close() override
    {
        flush();
        _fileManager.close();
    }

    void flush() override
    {
        writeBufferToFile();
    }

    bool write(const char *data, size_t size) override
    {
        if (!data || size == 0)
            return false;

        initFile();

        if (size > BufferSize)
        {
            flush();

            if (_currentSize + size > _maxFileSize)
                rotate();

            if (!ensureOpen())
                return false;

            size_t written = _fileManager.write(data, size);
            _fileManager.flush();
            _currentSize += written;
            return written == size;
        }

        if (_buffer.size() + size > BufferSize)
            flush();

        if (_currentSize + _buffer.size() + size > _maxFileSize)
            rotate();

        _buffer.append(data, data + size);
        return true;
    }

    void rotate()
    {
        close();

        if (_maxFiles == 0)
        {
            _fileManager.remove(_filePath.c_str());
            _currentSize = 0;
            return;
        }

        _fileManager.remove(createFilePath(_maxFiles).c_str());

        for (size_t i = _maxFiles; i > 0; --i)
        {
            std::string src = createFilePath(i - 1);
            if (!_fileManager.exists(src.c_str()))
                continue;

            std::string target = createFilePath(i);
            _fileManager.remove(target.c_str());
            _fileManager.rename(src.c_str(), target.c_str());
        }

        _currentSize = 0;
    }

    void setFilePath(const char *path) override
    {
        close();
        _filePath = path;
        _initialized = false;
        _currentSize = 0;
        parseFilePath();
    }

    std::string getFilePath() const override
    {
        return _filePath;
    }
};

} // namespace fmtlog
