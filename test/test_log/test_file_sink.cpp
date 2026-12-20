#include "test_platform.h"
#include <fmtlog/sinks/rotating_buffer_file_sink.h>
#include <map>
#include <stdint.h>
#include <string>
#include "unity.h"

namespace
{
    struct MemoryFile
    {
        std::string *text;
        size_t writeLimit;
        bool directory;
        int *flushes;

        explicit operator bool() const { return text != nullptr; }
        bool isDirectory() const { return directory; }
        size_t size() const { return text->size(); }
        void close() { text = nullptr; }
        void flush()
        {
            if (flushes)
                ++(*flushes);
        }

        size_t write(const uint8_t *data, size_t bytes)
        {
            if (bytes > writeLimit)
                bytes = writeLimit;
            text->append(reinterpret_cast<const char *>(data), bytes);
            return bytes;
        }
    };

    struct MemoryFS
    {
        std::map<std::string, std::string> files;
        size_t writeLimit = SIZE_MAX;
        bool failOpen = false;
        std::string failRenameFrom;
        std::string directory;
        bool failRemove = false;
        int flushes = 0;

        MemoryFile open(const char *path, const char *mode)
        {
            if (failOpen || (mode[0] == 'r' && !exists(path)))
                return {};
            return {&files[path], writeLimit, directory == path, &flushes};
        }

        bool exists(const char *path) const { return files.count(path) != 0; }
        bool remove(const char *path) { return !failRemove && files.erase(path) != 0; }

        bool rename(const char *source, const char *target)
        {
            if (failRenameFrom == source || !exists(source) || exists(target))
                return false;
            files[target] = files[source];
            files.erase(source);
            return true;
        }
    };

    struct CountingMutex
    {
        static int locks;
        static int unlocks;
        void lock() { ++locks; }
        void unlock() { ++unlocks; }
    };

    int CountingMutex::locks = 0;
    int CountingMutex::unlocks = 0;

    void test_fileSinkOpensExplicitlyAndAppends()
    {
        MemoryFS fs;
        fmtlog::FileSink<MemoryFS> nullPath(fs, nullptr);
        fmtlog::FileSink<MemoryFS> emptyPath(fs, "");
        TEST_ASSERT_FALSE(nullPath.open());
        TEST_ASSERT_FALSE(emptyPath.open());
        fmtlog::FileSink<MemoryFS> sink(fs, "/log");
        sink.write("ignored");
        TEST_ASSERT_FALSE(fs.exists("/log"));
        TEST_ASSERT_TRUE(sink.open());
        sink.write("a");
        fs.failOpen = true;
        TEST_ASSERT_TRUE(sink.open());
        sink.close();
        TEST_ASSERT_FALSE(sink.isOpen());
        TEST_ASSERT_FALSE(sink.open());
        fs.failOpen = false;
        TEST_ASSERT_TRUE(sink.open());
        sink.write("b");
        TEST_ASSERT_EQUAL_STRING("ab", fs.files["/log"].c_str());
    }

    void test_rotationKeepsNewestBackupsAndLocksOnce()
    {
        MemoryFS fs;
        fs.files["/log.txt"] = "ab";
        fmtlog::RotatingFileSink<MemoryFS, CountingMutex> sink(fs, "/log.txt", 3, 2);
        fmtlog::FileSink<MemoryFS, CountingMutex> &base = sink;
        TEST_ASSERT_TRUE(base.open());
        base.write("c");
        TEST_ASSERT_FALSE(fs.exists("/log.1.txt"));
        CountingMutex::locks = CountingMutex::unlocks = 0;
        base.write("def");
        TEST_ASSERT_EQUAL_INT(1, CountingMutex::locks);
        TEST_ASSERT_EQUAL_INT(1, CountingMutex::unlocks);
        TEST_ASSERT_EQUAL_STRING("abc", fs.files["/log.1.txt"].c_str());
        base.write("ghi");
        base.write("j");
        TEST_ASSERT_EQUAL_STRING("j", fs.files["/log.txt"].c_str());
        TEST_ASSERT_EQUAL_STRING("ghi", fs.files["/log.1.txt"].c_str());
        TEST_ASSERT_EQUAL_STRING("def", fs.files["/log.2.txt"].c_str());
        TEST_ASSERT_EQUAL_UINT(3, fs.files.size());
    }

    void test_manualRotationRespectsCloseAndDirectoryDots()
    {
        MemoryFS fs;
        fmtlog::RotatingFileSink<MemoryFS, CountingMutex> sink(fs, "/v1.0/log", 0, 1);
        TEST_ASSERT_FALSE(sink.rotate());
        TEST_ASSERT_TRUE(sink.open());
        sink.write("first");
        sink.write(" second");
        CountingMutex::locks = CountingMutex::unlocks = 0;
        TEST_ASSERT_TRUE(sink.rotate());
        TEST_ASSERT_EQUAL_INT(1, CountingMutex::locks);
        TEST_ASSERT_EQUAL_INT(1, CountingMutex::unlocks);
        TEST_ASSERT_TRUE(sink.isOpen());
        TEST_ASSERT_EQUAL_STRING("first second", fs.files["/v1.0/log.1"].c_str());
        sink.close();
        sink.write("ignored");
        TEST_ASSERT_FALSE(sink.rotate());
        TEST_ASSERT_EQUAL_STRING("", fs.files["/v1.0/log"].c_str());
    }

    void test_rotationReadsSizeAgainAfterReopen()
    {
        MemoryFS fs;
        fmtlog::RotatingFileSink<MemoryFS> sink(fs, "/log", 3, 1);
        TEST_ASSERT_TRUE(sink.open());
        sink.write("a");
        sink.close();
        fs.files["/log"] = "abc";
        TEST_ASSERT_TRUE(sink.open());
        sink.write("d");
        TEST_ASSERT_EQUAL_STRING("abc", fs.files["/log.1"].c_str());
        TEST_ASSERT_EQUAL_STRING("d", fs.files["/log"].c_str());
    }

    void test_rotationKeepsOversizedRecordIntact()
    {
        MemoryFS fs;
        fmtlog::RotatingFileSink<MemoryFS> sink(fs, "/log", 2, 1);
        TEST_ASSERT_TRUE(sink.open());
        sink.write("long");
        sink.write("");
        TEST_ASSERT_FALSE(fs.exists("/log.1"));
        sink.write("a");
        TEST_ASSERT_EQUAL_STRING("long", fs.files["/log.1"].c_str());
        TEST_ASSERT_EQUAL_STRING("a", fs.files["/log"].c_str());
    }

    void test_rotationCountsBytesWrittenAndAllowsZeroBackups()
    {
        MemoryFS fs;
        fs.writeLimit = 1;
        fmtlog::RotatingFileSink<MemoryFS> sink(fs, "/log", 2, 0);
        TEST_ASSERT_TRUE(sink.open());
        sink.write("ab");
        sink.write("c");
        TEST_ASSERT_EQUAL_STRING("ac", fs.files["/log"].c_str());
        sink.write("d");
        TEST_ASSERT_EQUAL_STRING("d", fs.files["/log"].c_str());
        TEST_ASSERT_EQUAL_UINT(1, fs.files.size());
        fs.failRemove = true;
        TEST_ASSERT_FALSE(sink.rotate());
        TEST_ASSERT_FALSE(sink.isOpen());
        TEST_ASSERT_EQUAL_STRING("d", fs.files["/log"].c_str());
    }

    void test_rotationStopsOnFilesystemFailure()
    {
        MemoryFS fs;
        fmtlog::RotatingFileSink<MemoryFS> sink(fs, "/log", 1, 1);
        TEST_ASSERT_TRUE(sink.open());
        sink.write("a");
        fs.failRenameFrom = "/log";
        sink.write("b");
        TEST_ASSERT_FALSE(sink.isOpen());
        TEST_ASSERT_EQUAL_STRING("a", fs.files["/log"].c_str());
        fs.failRenameFrom.clear();
        TEST_ASSERT_TRUE(sink.open());
        fs.failOpen = true;
        TEST_ASSERT_FALSE(sink.rotate());
        TEST_ASSERT_FALSE(sink.isOpen());
        TEST_ASSERT_EQUAL_STRING("a", fs.files["/log.1"].c_str());
        fs.failOpen = false;
        TEST_ASSERT_TRUE(sink.open());
        sink.write("c");
        fs.failRemove = true;
        TEST_ASSERT_FALSE(sink.rotate());
        TEST_ASSERT_FALSE(sink.isOpen());
        TEST_ASSERT_EQUAL_STRING("a", fs.files["/log.1"].c_str());
        TEST_ASSERT_EQUAL_STRING("c", fs.files["/log"].c_str());
    }

    void test_rotationRetryReusesFreeBackupSlot()
    {
        MemoryFS fs;
        fs.files = {{"/log", "a"}, {"/log.1", "b"}, {"/log.2", "c"}, {"/log.3", "d"}};
        fmtlog::RotatingFileSink<MemoryFS> sink(fs, "/log", 1, 3);
        fs.failRenameFrom = "/log";
        for (int attempt = 0; attempt < 2; ++attempt)
        {
            TEST_ASSERT_TRUE(sink.open());
            TEST_ASSERT_FALSE(sink.rotate());
            TEST_ASSERT_FALSE(sink.isOpen());
            TEST_ASSERT_FALSE(fs.exists("/log.1"));
            TEST_ASSERT_EQUAL_STRING("b", fs.files["/log.2"].c_str());
            TEST_ASSERT_EQUAL_STRING("c", fs.files["/log.3"].c_str());
        }
        fs.failRenameFrom.clear();
        TEST_ASSERT_TRUE(sink.open());
        sink.write("e");
        TEST_ASSERT_EQUAL_STRING("e", fs.files["/log"].c_str());
        TEST_ASSERT_EQUAL_STRING("a", fs.files["/log.1"].c_str());
        TEST_ASSERT_EQUAL_STRING("b", fs.files["/log.2"].c_str());
        TEST_ASSERT_EQUAL_STRING("c", fs.files["/log.3"].c_str());
    }

    void test_rotationResumesAfterBackupRenameFails()
    {
        MemoryFS fs;
        fs.files = {{".log", "a"}, {".log.1", "b"}, {".log.2", "c"}};
        fmtlog::RotatingFileSink<MemoryFS> sink(fs, ".log", 1, 3);
        fs.failRenameFrom = ".log.1";
        TEST_ASSERT_TRUE(sink.open());
        TEST_ASSERT_FALSE(sink.rotate());
        TEST_ASSERT_FALSE(sink.isOpen());
        TEST_ASSERT_FALSE(fs.exists(".log.2"));
        fs.failRenameFrom.clear();
        TEST_ASSERT_TRUE(sink.open());
        TEST_ASSERT_TRUE(sink.rotate());
        TEST_ASSERT_EQUAL_STRING("a", fs.files[".log.1"].c_str());
        TEST_ASSERT_EQUAL_STRING("b", fs.files[".log.2"].c_str());
        TEST_ASSERT_EQUAL_STRING("c", fs.files[".log.3"].c_str());
    }

    void test_fileSinkRejectsDirectory()
    {
        MemoryFS fs;
        fs.files["/log"] = "a";
        fs.directory = "/log";
        fmtlog::RotatingFileSink<MemoryFS> sink(fs, "/log", 1, 2);
        TEST_ASSERT_FALSE(sink.open());
        TEST_ASSERT_FALSE(sink.isOpen());
        TEST_ASSERT_EQUAL_STRING("a", fs.files["/log"].c_str());
    }

    struct FlagFile
    {
        std::string *text;
        bool directory;

        explicit operator bool() const { return text != nullptr; }
        bool isDirectory() const { return directory; }
        uint64_t size() const { return text->size(); }
        void close() { text = nullptr; }
        void flush() {}

        size_t write(const uint8_t *data, size_t bytes)
        {
            text->append(reinterpret_cast<const char *>(data), bytes);
            return bytes;
        }
    };

    struct FlagFS
    {
        static const int kAppendFlag = 0x19;

        std::map<std::string, std::string> files;
        std::string directory;
        int lastAppendFlags = -1;

        FlagFile open(const char *path, int flags)
        {
            if (flags == kAppendFlag)
            {
                lastAppendFlags = flags;
                return {&files[path], directory == path};
            }
            return {};
        }

        bool exists(const char *path) const { return files.count(path) != 0; }
        bool remove(const char *path) { return files.erase(path) != 0; }

        bool rename(const char *source, const char *target)
        {
            if (!exists(source) || exists(target))
                return false;
            files[target] = files[source];
            files.erase(source);
            return true;
        }
    };
}

namespace fmtlog
{
    template <>
    struct FileTraits<FlagFS>
    {
        static FlagFile openAppend(FlagFS &fs, const char *path)
        {
            return fs.open(path, FlagFS::kAppendFlag);
        }
    };
}

namespace
{
    void test_customFileTraits()
    {
        FlagFS fs;
        fs.files["/log.txt"] = "ab";
        fs.files["/log.1.txt"] = "old";
        fmtlog::RotatingFileSink<FlagFS> sink(fs, "/log.txt", 3, 2);
        TEST_ASSERT_TRUE(sink.open());
        TEST_ASSERT_EQUAL_INT(FlagFS::kAppendFlag, fs.lastAppendFlags);

        sink.write("cd");
        TEST_ASSERT_EQUAL_STRING("cd", fs.files["/log.txt"].c_str());
        TEST_ASSERT_EQUAL_STRING("ab", fs.files["/log.1.txt"].c_str());
        TEST_ASSERT_EQUAL_STRING("old", fs.files["/log.2.txt"].c_str());
    }

    void test_rotateOnInitArchivesExistingNonEmptyFileOnce()
    {
        MemoryFS fs;
        fs.files["/log.txt"] = "boot1";
        fmtlog::RotatingFileSink<MemoryFS, CountingMutex> sink(fs, "/log.txt", 0, 2, true);

        CountingMutex::locks = CountingMutex::unlocks = 0;
        TEST_ASSERT_TRUE(sink.open());
        TEST_ASSERT_EQUAL_INT(1, CountingMutex::locks);
        TEST_ASSERT_EQUAL_INT(1, CountingMutex::unlocks);
        TEST_ASSERT_EQUAL_STRING("boot1", fs.files["/log.1.txt"].c_str());
        TEST_ASSERT_EQUAL_STRING("", fs.files["/log.txt"].c_str());

        sink.write("boot2");
        sink.close();
        TEST_ASSERT_TRUE(sink.open());
        TEST_ASSERT_EQUAL_STRING("boot2", fs.files["/log.txt"].c_str());
        TEST_ASSERT_EQUAL_STRING("boot1", fs.files["/log.1.txt"].c_str());
        TEST_ASSERT_FALSE(fs.exists("/log.2.txt"));
    }

    void test_rotateOnInitSkipsMissingOrEmptyFileAndRetriesAfterFailure()
    {
        MemoryFS fs;
        fmtlog::RotatingFileSink<MemoryFS> fresh(fs, "/fresh.txt", 10, 2, true);
        TEST_ASSERT_TRUE(fresh.open());
        TEST_ASSERT_FALSE(fs.exists("/fresh.1.txt"));

        fs.files["/empty.txt"] = "";
        fmtlog::RotatingFileSink<MemoryFS> empty(fs, "/empty.txt", 10, 2, true);
        TEST_ASSERT_TRUE(empty.open());
        TEST_ASSERT_FALSE(fs.exists("/empty.1.txt"));

        fs.files["/retry.txt"] = "prev";
        fs.failRenameFrom = "/retry.txt";
        fmtlog::RotatingFileSink<MemoryFS> retry(fs, "/retry.txt", 10, 2, true);
        TEST_ASSERT_FALSE(retry.open());
        TEST_ASSERT_FALSE(retry.isOpen());
        fs.failRenameFrom.clear();
        TEST_ASSERT_TRUE(retry.open());
        TEST_ASSERT_EQUAL_STRING("prev", fs.files["/retry.1.txt"].c_str());
        TEST_ASSERT_EQUAL_STRING("", fs.files["/retry.txt"].c_str());
    }

    void test_rotatingSinkAcceptsFormatterWithOrWithoutRotateOnInit()
    {
        MemoryFS fs;
        fmtlog::PreambleFormatter custom;
        fmtlog::RotatingFileSink<MemoryFS> withoutFlag(fs, "/a.txt", 10, 1, custom);
        fmtlog::RotatingFileSink<MemoryFS> withFlag(fs, "/b.txt", 10, 1, true, custom);
        TEST_ASSERT_EQUAL_PTR(&custom, &withoutFlag.formatter());
        TEST_ASSERT_EQUAL_PTR(&custom, &withFlag.formatter());
    }

    void test_bufferedSinkBatchesAndFlushesOnFullFlushCloseAndDestroy()
    {
        MemoryFS fs;
        {
            fmtlog::RotatingBufferFileSink<MemoryFS, 6, CountingMutex> sink(fs, "/log.txt", 100, 2);
            sink.write("ignored");
            TEST_ASSERT_FALSE(fs.exists("/log.txt"));

            TEST_ASSERT_TRUE(sink.open());
            sink.write("ab");
            sink.write("cd");
            TEST_ASSERT_EQUAL_STRING("", fs.files["/log.txt"].c_str());
            TEST_ASSERT_EQUAL_INT(0, fs.flushes);

            sink.write("ef");
            TEST_ASSERT_EQUAL_STRING("abcdef", fs.files["/log.txt"].c_str());
            TEST_ASSERT_EQUAL_INT(1, fs.flushes);

            sink.write("gh");
            TEST_ASSERT_EQUAL_STRING("abcdef", fs.files["/log.txt"].c_str());
            TEST_ASSERT_EQUAL_INT(1, fs.flushes);

            sink.write("ijklm");
            TEST_ASSERT_EQUAL_STRING("abcdefgh", fs.files["/log.txt"].c_str());
            TEST_ASSERT_EQUAL_INT(2, fs.flushes);

            sink.flush();
            TEST_ASSERT_EQUAL_STRING("abcdefghijklm", fs.files["/log.txt"].c_str());
            TEST_ASSERT_EQUAL_INT(3, fs.flushes);

            sink.write("no");
            TEST_ASSERT_EQUAL_STRING("abcdefghijklm", fs.files["/log.txt"].c_str());
            TEST_ASSERT_EQUAL_INT(3, fs.flushes);
        }
        TEST_ASSERT_EQUAL_STRING("abcdefghijklmno", fs.files["/log.txt"].c_str());
    }

    void test_bufferedSinkRotatesUsingBufferedSizeAndFlushesOnRotateAndClose()
    {
        MemoryFS fs;
        fmtlog::RotatingBufferFileSink<MemoryFS, 8, CountingMutex> sink(fs, "/log.txt", 6, 2);
        fmtlog::RotatingFileSink<MemoryFS, CountingMutex> &rotBase = sink;
        fmtlog::FileSink<MemoryFS, CountingMutex> &fileBase = sink;

        TEST_ASSERT_TRUE(fileBase.open());
        fileBase.write("1234");
        TEST_ASSERT_EQUAL_STRING("", fs.files["/log.txt"].c_str());

        CountingMutex::locks = CountingMutex::unlocks = 0;
        fileBase.write("567");
        TEST_ASSERT_EQUAL_INT(1, CountingMutex::locks);
        TEST_ASSERT_EQUAL_INT(1, CountingMutex::unlocks);
        TEST_ASSERT_EQUAL_STRING("1234", fs.files["/log.1.txt"].c_str());
        TEST_ASSERT_EQUAL_STRING("", fs.files["/log.txt"].c_str());

        CountingMutex::locks = CountingMutex::unlocks = 0;
        TEST_ASSERT_TRUE(rotBase.rotate());
        TEST_ASSERT_EQUAL_INT(1, CountingMutex::locks);
        TEST_ASSERT_EQUAL_INT(1, CountingMutex::unlocks);
        TEST_ASSERT_EQUAL_STRING("567", fs.files["/log.1.txt"].c_str());
        TEST_ASSERT_EQUAL_STRING("1234", fs.files["/log.2.txt"].c_str());

        fileBase.write("end");
        fileBase.close();
        TEST_ASSERT_EQUAL_STRING("end", fs.files["/log.txt"].c_str());
    }

    void test_bufferedSinkOversizedWritePreservesOrderAndRotates()
    {
        MemoryFS fs;
        fs.files["/log.txt"] = "old";
        fmtlog::RotatingBufferFileSink<MemoryFS, 4> sink(fs, "/log.txt", 10, 2, true);
        TEST_ASSERT_TRUE(sink.open());
        TEST_ASSERT_EQUAL_STRING("old", fs.files["/log.1.txt"].c_str());

        sink.write("ab");
        TEST_ASSERT_EQUAL_STRING("", fs.files["/log.txt"].c_str());

        sink.write("12345");
        TEST_ASSERT_EQUAL_STRING("ab12345", fs.files["/log.txt"].c_str());
        TEST_ASSERT_EQUAL_INT(1, fs.flushes);

        sink.write("67890");
        TEST_ASSERT_EQUAL_STRING("ab12345", fs.files["/log.1.txt"].c_str());
        TEST_ASSERT_EQUAL_STRING("67890", fs.files["/log.txt"].c_str());
        TEST_ASSERT_EQUAL_INT(2, fs.flushes);
    }

    void test_bufferedSinkDrainsPartialWritesAndStopsOnZeroWrite()
    {
        MemoryFS fs;
        fs.writeLimit = 2;
        fmtlog::RotatingBufferFileSink<MemoryFS, 8> sink(fs, "/log.txt", 100, 1);
        TEST_ASSERT_TRUE(sink.open());

        sink.write("abc");
        sink.write("de");
        sink.flush();
        TEST_ASSERT_EQUAL_STRING("abcde", fs.files["/log.txt"].c_str());

        fs.writeLimit = 0;
        sink.close();
        TEST_ASSERT_TRUE(sink.open());
        sink.write("xyz");
        sink.flush();
        TEST_ASSERT_EQUAL_STRING("abcde", fs.files["/log.txt"].c_str());
    }
}

void runFileSinkTests()
{
    RUN_TEST(test_fileSinkOpensExplicitlyAndAppends);
    RUN_TEST(test_rotationKeepsNewestBackupsAndLocksOnce);
    RUN_TEST(test_manualRotationRespectsCloseAndDirectoryDots);
    RUN_TEST(test_rotationReadsSizeAgainAfterReopen);
    RUN_TEST(test_rotationKeepsOversizedRecordIntact);
    RUN_TEST(test_rotationCountsBytesWrittenAndAllowsZeroBackups);
    RUN_TEST(test_rotationStopsOnFilesystemFailure);
    RUN_TEST(test_rotationRetryReusesFreeBackupSlot);
    RUN_TEST(test_rotationResumesAfterBackupRenameFails);
    RUN_TEST(test_fileSinkRejectsDirectory);
    RUN_TEST(test_customFileTraits);
    RUN_TEST(test_rotateOnInitArchivesExistingNonEmptyFileOnce);
    RUN_TEST(test_rotateOnInitSkipsMissingOrEmptyFileAndRetriesAfterFailure);
    RUN_TEST(test_rotatingSinkAcceptsFormatterWithOrWithoutRotateOnInit);
    RUN_TEST(test_bufferedSinkBatchesAndFlushesOnFullFlushCloseAndDestroy);
    RUN_TEST(test_bufferedSinkRotatesUsingBufferedSizeAndFlushesOnRotateAndClose);
    RUN_TEST(test_bufferedSinkOversizedWritePreservesOrderAndRotates);
    RUN_TEST(test_bufferedSinkDrainsPartialWritesAndStopsOnZeroWrite);
}
