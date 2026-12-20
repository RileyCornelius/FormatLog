// More information about PlatformIO Unit Testing:
// https://docs.platformio.org/en/latest/advanced/unit-testing/index.html

#include "test_platform.h"
#include <FormatLog.h>
#include <array>
#include <string>
#include "unity.h"

using fmtlog::Level;
using fmtlog::LevelText;
using fmtlog::SourceFormat;
using fmtlog::TimeFormat;

#define ASSERT_TEXT(expected, actual) TEST_ASSERT_EQUAL_STRING(std::string(expected).c_str(), std::string(actual).c_str())

namespace
{
    std::string toString(fmtlog::string_view_t text)
    {
        return std::string(text.data(), text.size());
    }

    fmtlog::PreambleOptions makeOptions(TimeFormat time, LevelText level, SourceFormat source, bool color)
    {
        fmtlog::PreambleOptions options;
        options.time = time;
        options.level = level;
        options.source = source;
        options.color = color;
        return options;
    }

    const fmtlog::Formatter &payloadFormatter()
    {
        static const fmtlog::PreambleFormatter formatter(makeOptions(TimeFormat::None, LevelText::None, SourceFormat::None, false));
        return formatter;
    }

    const fmtlog::Formatter &levelFormatter()
    {
        static const fmtlog::PreambleFormatter formatter(makeOptions(TimeFormat::None, LevelText::Short, SourceFormat::None, false));
        return formatter;
    }

    const fmtlog::Formatter &sourceFormatter()
    {
        static const fmtlog::PreambleFormatter formatter(makeOptions(TimeFormat::None, LevelText::Short, SourceFormat::FileLineFunction, false));
        return formatter;
    }

    std::string render(const fmtlog::PreambleOptions &options, const fmtlog::LogMessage &message)
    {
        const fmtlog::PreambleFormatter formatter(options);
        fmtlog::memory_buf_t line;
        formatter.format(message, line);
        return toString(fmtlog::to_string_view(line));
    }

    fmtlog::LogMessage makeMessage(Level level, const fmtlog::SourceLocation &source)
    {
        const fmtlog::LogMessage message = {level, 1234, source, "hi"};
        return message;
    }

    fmtlog::LogMessage makeMessage(Level level)
    {
        return makeMessage(level, fmtlog::SourceLocation("src/main.cpp", 42, "setup"));
    }

    std::string sourceLine(const char *file)
    {
        return render(makeOptions(TimeFormat::None, LevelText::None, SourceFormat::File, false),
                      makeMessage(Level::Info, fmtlog::SourceLocation(file, 1, "")));
    }

    std::string makeLongText()
    {
        std::string text;
        for (size_t i = 0; i < FMT_LOG_BUFFER_SIZE * 3; ++i)
        {
            text.push_back(static_cast<char>('a' + i % 26));
        }
        return text;
    }

    const std::array<Level, 6> allLevels = {{Level::Trace, Level::Debug, Level::Info, Level::Warn, Level::Error, Level::Critical}};

    class CaptureSink : public fmtlog::MutexSink<fmtlog::NullMutex>
    {
    public:
        CaptureSink() : fmtlog::MutexSink<fmtlog::NullMutex>(), text(), flushes(0) {}
        explicit CaptureSink(const fmtlog::Formatter &formatter) : fmtlog::MutexSink<fmtlog::NullMutex>(formatter), text(), flushes(0) {}

        void reset()
        {
            text.clear();
            flushes = 0;
        }

        std::string text;
        int flushes;

        void write(fmtlog::string_view_t data) override
        {
            std::lock_guard<fmtlog::NullMutex> lock(_mutex);
            text.append(data.data(), data.size());
        }

        void flush() override
        {
            std::lock_guard<fmtlog::NullMutex> lock(_mutex);
            ++flushes;
        }
    };

    class OrderSink : public fmtlog::BasicSink
    {
    public:
        OrderSink(std::string &journal, char id) : fmtlog::BasicSink(payloadFormatter()), _journal(journal), _id(id) {}

        void write(fmtlog::string_view_t) override
        {
            _journal.push_back(_id);
        }

    private:
        std::string &_journal;
        char _id;
    };

    class RecordingSink : public fmtlog::Sink
    {
    public:
        RecordingSink() : messageLevel(Level::Off), messageTime(0), source(), payload(), _level(Level::Trace) {}

        void log(const fmtlog::LogMessage &message) override
        {
            messageLevel = message.level;
            messageTime = message.time;
            source = message.source;
            payload = toString(message.payload);
        }

        void write(fmtlog::string_view_t) override {}
        void flush() override {}

        void setLevel(Level level) override { _level = level; }
        Level level() const override { return _level; }
        bool shouldLog(Level level) const override { return level != Level::Off && level >= _level; }

        Level messageLevel;
        fmtlog::Timestamp messageTime;
        fmtlog::SourceLocation source;
        std::string payload;

    private:
        Level _level;
    };

    class BasicCaptureSink : public fmtlog::BasicSink
    {
    public:
        explicit BasicCaptureSink(const fmtlog::Formatter &formatter) : fmtlog::BasicSink(formatter), text(), flushes(0) {}

        void write(fmtlog::string_view_t data) override
        {
            text.append(data.data(), data.size());
        }

        void flush() override
        {
            ++flushes;
        }

        std::string text;
        int flushes;
    };

    CaptureSink macroSink;
} // namespace

void test_levelNameLetter()
{
    const std::array<const char *, 6> expected = {{"T", "D", "I", "W", "E", "C"}};
    for (size_t i = 0; i < allLevels.size(); ++i)
    {
        ASSERT_TEXT(expected[i], toString(fmtlog::levelName(allLevels[i], LevelText::Letter)));
    }
}

void test_levelNameShort()
{
    const std::array<const char *, 6> expected = {{"TRAC", "DBUG", "INFO", "WARN", "EROR", "CRIT"}};
    for (size_t i = 0; i < allLevels.size(); ++i)
    {
        ASSERT_TEXT(expected[i], toString(fmtlog::levelName(allLevels[i], LevelText::Short)));
    }
}

void test_levelNameFull()
{
    const std::array<const char *, 6> expected = {{"TRACE", "DEBUG", "INFO", "WARN", "ERROR", "CRITICAL"}};
    for (size_t i = 0; i < allLevels.size(); ++i)
    {
        ASSERT_TEXT(expected[i], toString(fmtlog::levelName(allLevels[i], LevelText::Full)));
    }
}

void test_levelNameNoneIsEmpty()
{
    for (size_t i = 0; i < allLevels.size(); ++i)
    {
        ASSERT_TEXT("", toString(fmtlog::levelName(allLevels[i], LevelText::None)));
    }
}

void test_levelNameOffIsEmpty()
{
    ASSERT_TEXT("", toString(fmtlog::levelName(Level::Off, LevelText::Letter)));
    ASSERT_TEXT("", toString(fmtlog::levelName(Level::Off, LevelText::Short)));
    ASSERT_TEXT("", toString(fmtlog::levelName(Level::Off, LevelText::Full)));
}

void test_loggerStartsAtConfiguredLevels()
{
    fmtlog::Logger logger;
    TEST_ASSERT_EQUAL(FMT_LOG_LEVEL, static_cast<int>(logger.getLevel()));
    TEST_ASSERT_EQUAL(FMT_LOG_FLUSH_LEVEL, static_cast<int>(logger.getFlushLevel()));
}

void test_loggerLevelFiltersMessages()
{
    fmtlog::Logger logger;
    CaptureSink sink(payloadFormatter());
    logger.addSink(sink);
    logger.setLevel(Level::Warn);

    logger.info("info");
    logger.warn("warn");
    logger.error("error");

    ASSERT_TEXT("warn" FMT_LOG_EOL "error" FMT_LOG_EOL, sink.text);
}

void test_loggerLevelOffDropsEverything()
{
    fmtlog::Logger logger;
    CaptureSink sink(payloadFormatter());
    logger.addSink(sink);
    logger.setLevel(Level::Off);

    logger.critical("critical");

    ASSERT_TEXT("", sink.text);
}

void test_messageLevelOffIsNeverLogged()
{
    fmtlog::Logger logger;
    CaptureSink sink(payloadFormatter());
    logger.addSink(sink);

    logger.log(fmtlog::SourceLocation(), Level::Off, "off");

    ASSERT_TEXT("", sink.text);
}

void test_loggerShouldLog()
{
    fmtlog::Logger logger;
    logger.setLevel(Level::Warn);

    TEST_ASSERT_FALSE(logger.shouldLog(Level::Info));
    TEST_ASSERT_TRUE(logger.shouldLog(Level::Warn));
    TEST_ASSERT_TRUE(logger.shouldLog(Level::Critical));
}

void test_loggerShouldLogRejectsOff()
{
    fmtlog::Logger logger;
    logger.setLevel(Level::Trace);
    TEST_ASSERT_FALSE(logger.shouldLog(Level::Off));

    logger.setLevel(Level::Off);
    TEST_ASSERT_FALSE(logger.shouldLog(Level::Off));
    TEST_ASSERT_FALSE(logger.shouldLog(Level::Critical));
}

void test_levelHelpersUseMatchingLevel()
{
    fmtlog::Logger logger;
    CaptureSink sink(levelFormatter());
    logger.addSink(sink);

    logger.trace("t");
    logger.debug("d");
    logger.info("i");
    logger.warn("w");
    logger.error("e");
    logger.critical("c");

    ASSERT_TEXT("[TRAC] t" FMT_LOG_EOL "[DBUG] d" FMT_LOG_EOL "[INFO] i" FMT_LOG_EOL
                "[WARN] w" FMT_LOG_EOL "[EROR] e" FMT_LOG_EOL "[CRIT] c" FMT_LOG_EOL,
                sink.text);
}

void test_levelHelpersOmitSourceLocation()
{
    fmtlog::Logger logger;
    CaptureSink sink(sourceFormatter());
    logger.addSink(sink);

    logger.info("hi");

    ASSERT_TEXT("[INFO] hi" FMT_LOG_EOL, sink.text);
}

void test_loggerFormatsPayloadArguments()
{
    fmtlog::Logger logger;
    CaptureSink sink(payloadFormatter());
    logger.addSink(sink);

    logger.info("x={} y={} z={:.2f}", 1, "two", 3.14159);

#if defined(FMT_LOG_USE_ETL_FORMAT)
    // ETL 20.49.0 always prints six fractional digits for f.
    ASSERT_TEXT("x=1 y=two z=3.141590" FMT_LOG_EOL, sink.text);
#else
    ASSERT_TEXT("x=1 y=two z=3.14" FMT_LOG_EOL, sink.text);
#endif
}

void test_formatFieldsAndEscapedBraces()
{
    FMT_LOG_PRINT("{{{1:04X}}} {0} ", true, static_cast<uint8_t>(42));
    FMT_LOG_PRINTLN("{} {}", static_cast<int8_t>(-7), std::string("ok"));
    ASSERT_TEXT("{002A} true -7 ok" FMT_LOG_EOL, macroSink.text);
}

void test_formatSizedStrings()
{
    std::string text("a\0b", 3);
    FMT_LOG_INFO("[{}] {}", text, fmtlog::string_view_t("xyz", 2));

    const std::string expected = "[" + text + "] xy" FMT_LOG_EOL;
    TEST_ASSERT_EQUAL_UINT(expected.size(), macroSink.text.size());
    TEST_ASSERT_EQUAL_MEMORY(expected.data(), macroSink.text.data(), expected.size());
}

#if defined(FMT_LOG_USE_ETL_FORMAT)
void test_formatEtlStrings()
{
    const etl::string<8> label("net{}");
    FMT_LOG_INFO(label);
    FMT_LOG_INFO("{} {}", label, etl::string_view("up"));
    ASSERT_TEXT("net{}" FMT_LOG_EOL "net{} up" FMT_LOG_EOL, macroSink.text);
}

void test_formatEtlNullPointer()
{
    FMT_LOG_INFO("{}", nullptr);
    ASSERT_TEXT("0x0" FMT_LOG_EOL, macroSink.text);
}

#if defined(ARDUINO)
void test_etlFormatsArduinoString()
{
    const String label("ESP32");
    etl::string<32> text;
    etl::format_to(text, "[{:>6.3}][{}]", label, String());
    TEST_ASSERT_EQUAL_STRING("[   ESP][]", text.c_str());

    FMT_LOG_PRINT("[{:>6.3}][{}]", label, String());
    ASSERT_TEXT(text.c_str(), macroSink.text);
}
#endif
#endif

#if defined(ARDUINO)
void test_formatArduinoStrings()
{
    String label("net{}");
    FMT_LOG_INFO(label);
    FMT_LOG_INFO("{} {}", label, String("up"));
    ASSERT_TEXT("net{}" FMT_LOG_EOL "net{} up" FMT_LOG_EOL, macroSink.text);
}
#endif

void test_logPassesMessageFieldsToSink()
{
    fmtlog::Logger logger;
    RecordingSink sink;
    logger.addSink(sink);

    const fmtlog::Timestamp before = fmtlog::now();
    logger.log(fmtlog::SourceLocation("lib/file.cpp", 7, "run"), Level::Warn, "v={}", 3);
    const fmtlog::Timestamp after = fmtlog::now();

    TEST_ASSERT_EQUAL(static_cast<int>(Level::Warn), static_cast<int>(sink.messageLevel));
    TEST_ASSERT_TRUE(before <= sink.messageTime && sink.messageTime <= after);
    TEST_ASSERT_EQUAL_STRING("lib/file.cpp", sink.source.file);
    TEST_ASSERT_EQUAL(7, sink.source.line);
    TEST_ASSERT_EQUAL_STRING("run", sink.source.function);
    ASSERT_TEXT("v=3", sink.payload);
}

void test_sinkLevelFiltersIndependentlyOfLogger()
{
    fmtlog::Logger logger;
    CaptureSink warnSink(payloadFormatter());
    CaptureSink allSink(payloadFormatter());
    warnSink.setLevel(Level::Warn);
    logger.addSink(warnSink);
    logger.addSink(allSink);

    logger.info("info");
    logger.warn("warn");

    ASSERT_TEXT("warn" FMT_LOG_EOL, warnSink.text);
    ASSERT_TEXT("info" FMT_LOG_EOL "warn" FMT_LOG_EOL, allSink.text);
}

void test_sinkLevelOffDropsEverything()
{
    fmtlog::Logger logger;
    CaptureSink sink(payloadFormatter());
    sink.setLevel(Level::Off);
    logger.addSink(sink);

    logger.critical("critical");

    ASSERT_TEXT("", sink.text);
}

void test_sinkShouldLog()
{
    CaptureSink sink;
    sink.setLevel(Level::Error);

    TEST_ASSERT_EQUAL(static_cast<int>(Level::Error), static_cast<int>(sink.level()));
    TEST_ASSERT_FALSE(sink.shouldLog(Level::Warn));
    TEST_ASSERT_TRUE(sink.shouldLog(Level::Error));
    TEST_ASSERT_TRUE(sink.shouldLog(Level::Critical));
}

void test_sinkShouldLogRejectsOff()
{
    CaptureSink sink;

    TEST_ASSERT_EQUAL(static_cast<int>(Level::Trace), static_cast<int>(sink.level()));
    TEST_ASSERT_FALSE(sink.shouldLog(Level::Off));
}

void test_basicSinkWritesAndFlushes()
{
    fmtlog::Logger logger;
    BasicCaptureSink sink(payloadFormatter());
    logger.addSink(sink);

    logger.info("hello");
    logger.flush();

    ASSERT_TEXT("hello" FMT_LOG_EOL, sink.text);
    TEST_ASSERT_EQUAL(1, sink.flushes);
}

void test_flushLevelFlushesAtOrAboveLevel()
{
    fmtlog::Logger logger;
    CaptureSink sink(payloadFormatter());
    logger.addSink(sink);
    logger.setFlushLevel(Level::Warn);

    logger.info("info");
    TEST_ASSERT_EQUAL(0, sink.flushes);
    logger.warn("warn");
    TEST_ASSERT_EQUAL(1, sink.flushes);
    logger.error("error");
    TEST_ASSERT_EQUAL(2, sink.flushes);
}

void test_flushLevelOffNeverFlushes()
{
    fmtlog::Logger logger;
    CaptureSink sink(payloadFormatter());
    logger.addSink(sink);
    logger.setFlushLevel(Level::Off);

    logger.critical("critical");

    TEST_ASSERT_EQUAL(0, sink.flushes);
}

void test_flushReachesSinkThatFilteredMessage()
{
    fmtlog::Logger logger;
    CaptureSink sink(payloadFormatter());
    sink.setLevel(Level::Off);
    logger.addSink(sink);
    logger.setFlushLevel(Level::Warn);

    logger.error("error");

    ASSERT_TEXT("", sink.text);
    TEST_ASSERT_EQUAL(1, sink.flushes);
}

void test_filteredMessageDoesNotFlush()
{
    fmtlog::Logger logger;
    CaptureSink sink(payloadFormatter());
    logger.addSink(sink);
    logger.setLevel(Level::Error);
    logger.setFlushLevel(Level::Trace);

    logger.warn("warn");

    TEST_ASSERT_EQUAL(0, sink.flushes);
}

void test_printDoesNotFlush()
{
    fmtlog::Logger logger;
    CaptureSink sink(payloadFormatter());
    logger.addSink(sink);
    logger.setFlushLevel(Level::Trace);

    logger.print("a");
    logger.println("b");
    logger.println();

    TEST_ASSERT_EQUAL(0, sink.flushes);
}

void test_flushCallsEverySink()
{
    fmtlog::Logger logger;
    CaptureSink first(payloadFormatter());
    CaptureSink second(payloadFormatter());
    logger.addSink(first);
    logger.addSink(second);

    logger.flush();

    TEST_ASSERT_EQUAL(1, first.flushes);
    TEST_ASSERT_EQUAL(1, second.flushes);
}

void test_formatterEmptyPreambleHasNoSpace()
{
    const fmtlog::PreambleOptions options = makeOptions(TimeFormat::None, LevelText::None, SourceFormat::None, false);
    ASSERT_TEXT("hi" FMT_LOG_EOL, render(options, makeMessage(Level::Error)));
}

void test_formatterTimeMillis()
{
    const fmtlog::PreambleOptions options = makeOptions(TimeFormat::Millis, LevelText::None, SourceFormat::None, false);
    ASSERT_TEXT("[   1234] hi" FMT_LOG_EOL, render(options, makeMessage(Level::Error)));
}

void test_formatterTimeHHMMSS()
{
    const fmtlog::PreambleOptions options = makeOptions(TimeFormat::HHMMSS, LevelText::None, SourceFormat::None, false);
    const fmtlog::LogMessage zero = {Level::Error, 0, fmtlog::SourceLocation(), "hi"};
    const fmtlog::LogMessage hms = {Level::Error, 3661999, fmtlog::SourceLocation(), "hi"};
    const fmtlog::LogMessage over100h = {Level::Error, 360000000, fmtlog::SourceLocation(), "hi"};

    ASSERT_TEXT("[00:00:00] hi" FMT_LOG_EOL, render(options, zero));
    ASSERT_TEXT("[01:01:01] hi" FMT_LOG_EOL, render(options, hms));
    ASSERT_TEXT("[100:00:00] hi" FMT_LOG_EOL, render(options, over100h));
}

void test_formatterTimeHHMMSSMS()
{
    const fmtlog::PreambleOptions options = makeOptions(TimeFormat::HHMMSSMS, LevelText::None, SourceFormat::None, false);
    const fmtlog::LogMessage zero = {Level::Error, 0, fmtlog::SourceLocation(), "hi"};
    const fmtlog::LogMessage padded = {Level::Error, 3661005, fmtlog::SourceLocation(), "hi"};
    const fmtlog::LogMessage hms = {Level::Error, 3661999, fmtlog::SourceLocation(), "hi"};
    const fmtlog::LogMessage over100h = {Level::Error, 360000000, fmtlog::SourceLocation(), "hi"};

    ASSERT_TEXT("[00:00:00.000] hi" FMT_LOG_EOL, render(options, zero));
    ASSERT_TEXT("[01:01:01.005] hi" FMT_LOG_EOL, render(options, padded));
    ASSERT_TEXT("[01:01:01.999] hi" FMT_LOG_EOL, render(options, hms));
    ASSERT_TEXT("[100:00:00.000] hi" FMT_LOG_EOL, render(options, over100h));
}

void test_formatterLevelLetter()
{
    const fmtlog::PreambleOptions options = makeOptions(TimeFormat::None, LevelText::Letter, SourceFormat::None, false);
    ASSERT_TEXT("[E] hi" FMT_LOG_EOL, render(options, makeMessage(Level::Error)));
}

void test_formatterLevelShort()
{
    const fmtlog::PreambleOptions options = makeOptions(TimeFormat::None, LevelText::Short, SourceFormat::None, false);
    ASSERT_TEXT("[EROR] hi" FMT_LOG_EOL, render(options, makeMessage(Level::Error)));
}

void test_formatterLevelFull()
{
    const fmtlog::PreambleOptions options = makeOptions(TimeFormat::None, LevelText::Full, SourceFormat::None, false);
    ASSERT_TEXT("[ERROR] hi" FMT_LOG_EOL, render(options, makeMessage(Level::Error)));
}

void test_formatterSourceFile()
{
    const fmtlog::PreambleOptions options = makeOptions(TimeFormat::None, LevelText::None, SourceFormat::File, false);
    ASSERT_TEXT("[main] hi" FMT_LOG_EOL, render(options, makeMessage(Level::Error)));
}

void test_formatterSourceFileLine()
{
    const fmtlog::PreambleOptions options = makeOptions(TimeFormat::None, LevelText::None, SourceFormat::FileLine, false);
    ASSERT_TEXT("[main:42] hi" FMT_LOG_EOL, render(options, makeMessage(Level::Error)));
}

void test_formatterSourceFileLineFunction()
{
    const fmtlog::PreambleOptions options = makeOptions(TimeFormat::None, LevelText::None, SourceFormat::FileLineFunction, false);
    ASSERT_TEXT("[main:42 setup()] hi" FMT_LOG_EOL, render(options, makeMessage(Level::Error)));
}

void test_formatterMissingFunctionFallsBackToFileLine()
{
    const fmtlog::PreambleOptions options = makeOptions(TimeFormat::None, LevelText::None, SourceFormat::FileLineFunction, false);
    const fmtlog::LogMessage message = makeMessage(Level::Error, fmtlog::SourceLocation("src/main.cpp", 42, ""));
    ASSERT_TEXT("[main:42] hi" FMT_LOG_EOL, render(options, message));
}

void test_formatterEmptySourceIsOmitted()
{
    const fmtlog::LogMessage message = makeMessage(Level::Error, fmtlog::SourceLocation());
    const std::array<SourceFormat, 3> formats = {{SourceFormat::File, SourceFormat::FileLine, SourceFormat::FileLineFunction}};
    for (size_t i = 0; i < formats.size(); ++i)
    {
        ASSERT_TEXT("[EROR] hi" FMT_LOG_EOL, render(makeOptions(TimeFormat::None, LevelText::Short, formats[i], false), message));
    }
}

void test_formatterFullPreambleOrder()
{
    const fmtlog::PreambleOptions options = makeOptions(TimeFormat::Millis, LevelText::Full, SourceFormat::FileLineFunction, false);
    ASSERT_TEXT("[   1234][ERROR][main:42 setup()] hi" FMT_LOG_EOL, render(options, makeMessage(Level::Error)));
}

void test_formatterColorWrapsLine()
{
    const fmtlog::PreambleOptions options = makeOptions(TimeFormat::None, LevelText::Short, SourceFormat::FileLine, true);
    ASSERT_TEXT("\033[1;33m[WARN][main:42] hi\033[0m" FMT_LOG_EOL, render(options, makeMessage(Level::Warn)));
}

void test_formatterColorWithEmptyPreamble()
{
    const fmtlog::PreambleOptions options = makeOptions(TimeFormat::None, LevelText::None, SourceFormat::None, true);
    ASSERT_TEXT("\033[1;33mhi\033[0m" FMT_LOG_EOL, render(options, makeMessage(Level::Warn)));
}

void test_formatterColorPerLevel()
{
    const fmtlog::PreambleOptions options = makeOptions(TimeFormat::None, LevelText::None, SourceFormat::None, true);
    const std::array<const char *, 6> colors = {{"\033[1;37m", "\033[1;32m", "\033[1;36m", "\033[1;33m", "\033[1;91m", "\033[1;91m"}};
    for (size_t i = 0; i < allLevels.size(); ++i)
    {
        ASSERT_TEXT(std::string(colors[i]) + "hi\033[0m" FMT_LOG_EOL, render(options, makeMessage(allLevels[i])));
    }
}

void test_formatterColorForLevelOffIsReset()
{
    // Off has no color of its own, so the line opens with the reset code.
    const fmtlog::PreambleOptions options = makeOptions(TimeFormat::None, LevelText::None, SourceFormat::None, true);
    ASSERT_TEXT("\033[0mhi\033[0m" FMT_LOG_EOL, render(options, makeMessage(Level::Off)));
}

void test_formatterStripsUnixDirectories()
{
    ASSERT_TEXT("[main] hi" FMT_LOG_EOL, sourceLine("/home/user/project/src/main.cpp"));
}

void test_formatterStripsWindowsDirectories()
{
    ASSERT_TEXT("[main] hi" FMT_LOG_EOL, sourceLine("C:\\proj\\src\\main.cpp"));
}

void test_formatterStripsMixedDirectories()
{
    ASSERT_TEXT("[main] hi" FMT_LOG_EOL, sourceLine("C:\\proj/src\\dir/main.cpp"));
}

void test_formatterStripsOnlyLastExtension()
{
    ASSERT_TEXT("[c.test] hi" FMT_LOG_EOL, sourceLine("lib/c.test.cpp"));
}

void test_formatterIgnoresDotsInDirectories()
{
    ASSERT_TEXT("[file] hi" FMT_LOG_EOL, sourceLine("dir.v2/file"));
}

void test_formatterKeepsFileWithoutExtension()
{
    ASSERT_TEXT("[Makefile] hi" FMT_LOG_EOL, sourceLine("Makefile"));
}

void test_formatterKeepsDotFileName()
{
    ASSERT_TEXT("[.cpp] hi" FMT_LOG_EOL, sourceLine("src/.cpp"));
}

void test_formatterSetOptionsChangesOutput()
{
    fmtlog::PreambleFormatter formatter(makeOptions(TimeFormat::None, LevelText::None, SourceFormat::None, false));
    formatter.setOptions(makeOptions(TimeFormat::None, LevelText::Letter, SourceFormat::None, false));

    TEST_ASSERT_EQUAL(static_cast<int>(LevelText::Letter), static_cast<int>(formatter.options().level));

    fmtlog::memory_buf_t line;
    formatter.format(makeMessage(Level::Info), line);
    ASSERT_TEXT("[I] hi" FMT_LOG_EOL, toString(fmtlog::to_string_view(line)));
}

void test_sinkUsesDefaultFormatter()
{
    CaptureSink sink;
    TEST_ASSERT_EQUAL_PTR(&fmtlog::defaultFormatter(), &sink.formatter());
}

void test_setFormatterChangesSinkOutput()
{
    fmtlog::Logger logger;
    CaptureSink sink(payloadFormatter());
    logger.addSink(sink);

    logger.info("before");
    sink.setFormatter(levelFormatter());
    logger.info("after");

    TEST_ASSERT_EQUAL_PTR(&levelFormatter(), &sink.formatter());
    ASSERT_TEXT("before" FMT_LOG_EOL "[INFO] after" FMT_LOG_EOL, sink.text);
}

#if defined(ARDUINO)
namespace
{
    struct CapturePort : Print
    {
        std::string text;

        size_t write(uint8_t byte) override
        {
            text.push_back(static_cast<char>(byte));
            return 1;
        }
    };

    CapturePort portA, portB;

    struct CountingMutex
    {
        static int locks;
        static int unlocks;

        void lock() { ++locks; }
        void unlock() noexcept { ++unlocks; }
    };

    int CountingMutex::locks = 0;
    int CountingMutex::unlocks = 0;
}

void test_printSinkUsesSelectedMutex()
{
    CapturePort port;
    fmtlog::PrintSinkT<CountingMutex> sink(port);
    fmtlog::PrintSink defaultSink(port);
    CountingMutex::locks = CountingMutex::unlocks = 0;

    sink.write("a");
    TEST_ASSERT_EQUAL_INT(1, CountingMutex::locks);
    TEST_ASSERT_EQUAL_INT(1, CountingMutex::unlocks);
    sink.flush();
    defaultSink.write("b");
    defaultSink.flush();

    TEST_ASSERT_EQUAL_INT(2, CountingMutex::locks);
    TEST_ASSERT_EQUAL_INT(2, CountingMutex::unlocks);
    ASSERT_TEXT("ab", port.text);
}

void test_serialSinkIsSharedPerPort()
{
    portA.text.clear();
    portB.text.clear();
    TEST_ASSERT_TRUE(FMT_LOG_ADD_SERIAL_SINK(portA));
    TEST_ASSERT_TRUE(LOG_ADD_SERIAL_SINK(portB));
    TEST_ASSERT_FALSE(LOG_ADD_SERIAL_SINK(portA));
    FMT_LOG_PRINT("a");
    TEST_ASSERT_TRUE(FMT_LOG_REMOVE_SERIAL_SINK(portA));
    FMT_LOG_PRINT("b");
    TEST_ASSERT_TRUE(LOG_REMOVE_SERIAL_SINK(portB));

    ASSERT_TEXT("a", portA.text);
    ASSERT_TEXT("ab", portB.text);
}
#endif

void test_addSinkRejectsDuplicate()
{
    fmtlog::Logger logger;
    CaptureSink sink(payloadFormatter());

    TEST_ASSERT_TRUE(logger.addSink(sink));
    TEST_ASSERT_FALSE(logger.addSink(sink));

    logger.info("once");
    ASSERT_TEXT("once" FMT_LOG_EOL, sink.text);
}

void test_addSinkRejectsWhenFull()
{
    fmtlog::Logger logger;
    std::array<CaptureSink, FMT_LOG_MAX_SINKS> sinks;
    CaptureSink extra;

    for (size_t i = 0; i < sinks.size(); ++i)
    {
        TEST_ASSERT_TRUE(logger.addSink(sinks[i]));
    }
    TEST_ASSERT_FALSE(logger.addSink(extra));

    logger.info("hi");
    for (size_t i = 0; i < sinks.size(); ++i)
    {
        TEST_ASSERT_FALSE(sinks[i].text.empty());
    }
    TEST_ASSERT_TRUE(extra.text.empty());
}

void test_removeSinkDetaches()
{
    fmtlog::Logger logger;
    CaptureSink sink(payloadFormatter());
    logger.addSink(sink);

    TEST_ASSERT_TRUE(logger.removeSink(sink));

    logger.info("hi");
    logger.println("raw");
    ASSERT_TEXT("", sink.text);
}

void test_removeSinkAbsentReturnsFalse()
{
    fmtlog::Logger logger;
    CaptureSink attached(payloadFormatter());
    CaptureSink absent(payloadFormatter());
    logger.addSink(attached);

    TEST_ASSERT_FALSE(logger.removeSink(absent));
    TEST_ASSERT_TRUE(logger.removeSink(attached));
    TEST_ASSERT_FALSE(logger.removeSink(attached));
}

void test_removeSinkCompactsRemainingSinks()
{
    if (FMT_LOG_MAX_SINKS < 3)
    {
        TEST_IGNORE_MESSAGE("needs FMT_LOG_MAX_SINKS >= 3");
    }
    fmtlog::Logger logger;
    std::string journal;
    OrderSink a(journal, 'A');
    OrderSink b(journal, 'B');
    OrderSink c(journal, 'C');
    logger.addSink(a);
    logger.addSink(b);
    logger.addSink(c);

    TEST_ASSERT_TRUE(logger.removeSink(b));
    logger.info("hi");

    ASSERT_TEXT("AC", journal);
}

void test_addSinkAfterRemoveAppendsLast()
{
    if (FMT_LOG_MAX_SINKS < 3)
    {
        TEST_IGNORE_MESSAGE("needs FMT_LOG_MAX_SINKS >= 3");
    }
    fmtlog::Logger logger;
    std::string journal;
    OrderSink a(journal, 'A');
    OrderSink b(journal, 'B');
    OrderSink c(journal, 'C');
    OrderSink d(journal, 'D');
    logger.addSink(a);
    logger.addSink(b);
    logger.addSink(c);

    logger.removeSink(a);
    TEST_ASSERT_TRUE(logger.addSink(d));
    logger.info("hi");

    ASSERT_TEXT("BCD", journal);
}

void test_removeSinkFreesSlotWhenFull()
{
    fmtlog::Logger logger;
    std::array<CaptureSink, FMT_LOG_MAX_SINKS> sinks;
    CaptureSink extra;
    for (size_t i = 0; i < sinks.size(); ++i)
    {
        logger.addSink(sinks[i]);
    }

    TEST_ASSERT_TRUE(logger.removeSink(sinks[0]));
    TEST_ASSERT_TRUE(logger.addSink(extra));

    logger.info("hi");
    TEST_ASSERT_TRUE(sinks[0].text.empty());
    for (size_t i = 1; i < sinks.size(); ++i)
    {
        TEST_ASSERT_FALSE(sinks[i].text.empty());
    }
    TEST_ASSERT_FALSE(extra.text.empty());
}

void test_printIgnoresLoggerAndSinkLevels()
{
    fmtlog::Logger logger;
    CaptureSink sink(payloadFormatter());
    logger.addSink(sink);
    logger.setLevel(Level::Off);
    sink.setLevel(Level::Off);

    logger.print("a{}", 1);
    logger.println("b{}", 2);
    logger.println();

    ASSERT_TEXT("a1b2" FMT_LOG_EOL FMT_LOG_EOL, sink.text);
}

void test_printWritesNoPreamble()
{
    fmtlog::Logger logger;
    CaptureSink sink(sourceFormatter());
    logger.addSink(sink);

    logger.print("raw");

    ASSERT_TEXT("raw", sink.text);
}

void test_printlnAppendsEol()
{
    fmtlog::Logger logger;
    CaptureSink sink(payloadFormatter());
    logger.addSink(sink);

    logger.println("x={}", 5);

    ASSERT_TEXT("x=5" FMT_LOG_EOL, sink.text);
}

void test_printlnWithoutArgumentsWritesEol()
{
    fmtlog::Logger logger;
    CaptureSink sink(payloadFormatter());
    logger.addSink(sink);

    logger.println();

    ASSERT_TEXT(FMT_LOG_EOL, sink.text);
}

void test_printSingleValues()
{
    fmtlog::Logger logger;
    CaptureSink sink(payloadFormatter());
    logger.addSink(sink);
    const char *text = "c{}";
    const std::string str("s{}");

    logger.print(42);
    logger.print(text);
    logger.println(str);

    ASSERT_TEXT("42c{}s{}" FMT_LOG_EOL, sink.text);
}

void test_singleIntValue()
{
    fmtlog::Logger logger;
    CaptureSink sink(payloadFormatter());
    logger.addSink(sink);

    logger.info(42);

    ASSERT_TEXT("42" FMT_LOG_EOL, sink.text);
}

void test_singleCStringIsNotFormatString()
{
    fmtlog::Logger logger;
    CaptureSink sink(payloadFormatter());
    logger.addSink(sink);
    const char *text = "a{}b";

    logger.info(text);

    ASSERT_TEXT("a{}b" FMT_LOG_EOL, sink.text);
}

void test_writableCharBufferIsNotFormatString()
{
    fmtlog::Logger logger;
    CaptureSink sink(payloadFormatter());
    logger.addSink(sink);
    char buffer[16] = "a{}b";

    logger.info(buffer);

    ASSERT_TEXT("a{}b" FMT_LOG_EOL, sink.text);
}

void test_constPointerObjectFormats()
{
    fmtlog::Logger logger;
    CaptureSink sink(payloadFormatter());
    logger.addSink(sink);
    static const char *const tag = "net";

    logger.info("[{}]", tag);

    ASSERT_TEXT("[net]" FMT_LOG_EOL, sink.text);
}

void test_singleStdStringIsNotFormatString()
{
    fmtlog::Logger logger;
    CaptureSink sink(payloadFormatter());
    logger.addSink(sink);
    const std::string text("x{}y");

    logger.info(text);

    ASSERT_TEXT("x{}y" FMT_LOG_EOL, sink.text);
}

void test_singleValueLevelHelpers()
{
    fmtlog::Logger logger;
    CaptureSink sink(levelFormatter());
    logger.addSink(sink);

    logger.trace(1);
    logger.debug(2);
    logger.info(3);
    logger.warn(4);
    logger.error(5);
    logger.critical(6);
    logger.log(fmtlog::SourceLocation(), Level::Info, 7);

    ASSERT_TEXT("[TRAC] 1" FMT_LOG_EOL "[DBUG] 2" FMT_LOG_EOL "[INFO] 3" FMT_LOG_EOL "[WARN] 4" FMT_LOG_EOL
                "[EROR] 5" FMT_LOG_EOL "[CRIT] 6" FMT_LOG_EOL "[INFO] 7" FMT_LOG_EOL,
                sink.text);
}

void test_stringLiteralOnlyLog()
{
    fmtlog::Logger logger;
    CaptureSink sink(payloadFormatter());
    logger.addSink(sink);

    logger.info("plain text");

    ASSERT_TEXT("plain text" FMT_LOG_EOL, sink.text);
}

void test_stringLiteralWithoutArgsIsPrintedVerbatim()
{
    fmtlog::Logger logger;
    CaptureSink sink(payloadFormatter());
    logger.addSink(sink);

    logger.info("{{x}}");

    ASSERT_TEXT("{{x}}" FMT_LOG_EOL, sink.text);
}

void test_longPayloadIsNotTruncated()
{
    fmtlog::Logger logger;
    CaptureSink sink(levelFormatter());
    logger.addSink(sink);
    const std::string text = makeLongText();

    logger.info("{}", text);

    ASSERT_TEXT("[INFO] " + text + FMT_LOG_EOL, sink.text);
}

void test_longPrintlnIsNotTruncated()
{
    fmtlog::Logger logger;
    CaptureSink sink(payloadFormatter());
    logger.addSink(sink);
    const std::string text = makeLongText();

    logger.println("{}", text);

    ASSERT_TEXT(text + FMT_LOG_EOL, sink.text);
}

void test_freeFunctionsReachDefaultLogger()
{
    macroSink.setFormatter(levelFormatter());

    fmtlog::trace("t");
    fmtlog::debug("d={}", 2);
    fmtlog::info(3);
    fmtlog::warn(std::string("w"));
    fmtlog::error("e");
    fmtlog::critical("c");

    ASSERT_TEXT("[TRAC] t" FMT_LOG_EOL "[DBUG] d=2" FMT_LOG_EOL "[INFO] 3" FMT_LOG_EOL
                "[WARN] w" FMT_LOG_EOL "[EROR] e" FMT_LOG_EOL "[CRIT] c" FMT_LOG_EOL,
                macroSink.text);
}

void test_defaultLoggerLogOverloads()
{
    macroSink.setFormatter(sourceFormatter());
    fmtlog::Logger &logger = fmtlog::defaultLogger();
    const fmtlog::SourceLocation source("dir/main.cpp", 7, "run");

    logger.log(Level::Info, "a");
    logger.log(Level::Info, "b={}", 1);
    logger.log(Level::Info, 2);
    logger.log(source, Level::Info, "c");
    logger.log(source, Level::Info, "d={}", 3);
    logger.log(source, Level::Info, 4);

    ASSERT_TEXT("[INFO] a" FMT_LOG_EOL "[INFO] b=1" FMT_LOG_EOL "[INFO] 2" FMT_LOG_EOL
                "[INFO][main:7 run()] c" FMT_LOG_EOL "[INFO][main:7 run()] d=3" FMT_LOG_EOL "[INFO][main:7 run()] 4" FMT_LOG_EOL,
                macroSink.text);
}

void test_fmtLogMacrosReachDefaultLogger()
{
    macroSink.setFormatter(levelFormatter());

    FMT_LOG_TRACE("t");
    FMT_LOG_DEBUG("d");
    FMT_LOG_INFO("i={}", 1);
    FMT_LOG_WARN("w");
    FMT_LOG_ERROR("e");
    FMT_LOG_CRITICAL("c");

    ASSERT_TEXT("[TRAC] t" FMT_LOG_EOL "[DBUG] d" FMT_LOG_EOL "[INFO] i=1" FMT_LOG_EOL
                "[WARN] w" FMT_LOG_EOL "[EROR] e" FMT_LOG_EOL "[CRIT] c" FMT_LOG_EOL,
                macroSink.text);
}

void test_shortLogMacrosReachDefaultLogger()
{
    macroSink.setFormatter(levelFormatter());

    LOG_TRACE("t");
    LOG_DEBUG("d");
    LOG_INFO("i={}", 1);
    LOG_WARN("w");
    LOG_ERROR("e");
    LOG_CRITICAL("c");

    ASSERT_TEXT("[TRAC] t" FMT_LOG_EOL "[DBUG] d" FMT_LOG_EOL "[INFO] i=1" FMT_LOG_EOL
                "[WARN] w" FMT_LOG_EOL "[EROR] e" FMT_LOG_EOL "[CRIT] c" FMT_LOG_EOL,
                macroSink.text);
}

void test_printMacrosReachDefaultLogger()
{
    FMT_LOG_PRINT("a");
    FMT_LOG_PRINTLN("b{}", 1);
    LOG_PRINT(2);
    LOG_PRINTLN();

    ASSERT_TEXT("ab1" FMT_LOG_EOL "2" FMT_LOG_EOL, macroSink.text);
}

void test_macroSingleValue()
{
    const char *text = "v{}";

    LOG_INFO(42);
    FMT_LOG_WARN(text);

    ASSERT_TEXT("42" FMT_LOG_EOL "v{}" FMT_LOG_EOL, macroSink.text);
}

void test_macroRecordsSourceLocation()
{
    macroSink.setFormatter(sourceFormatter());

    const int line = __LINE__ + 1;
    LOG_INFO("here");

    ASSERT_TEXT("[INFO][test_log:" + std::to_string(line) + " test_macroRecordsSourceLocation()] here" FMT_LOG_EOL, macroSink.text);
}

void test_macroFilteredAtRuntimeWritesNothing()
{
    FMT_LOG_SET_LEVEL(Level::Warn);

    LOG_INFO("{}", 1);
    FMT_LOG_DEBUG("{}", 2);
    TEST_ASSERT_EQUAL_STRING("", macroSink.text.c_str());

    LOG_WARN("{}", 3);
    ASSERT_TEXT("3" FMT_LOG_EOL, macroSink.text);
}

void test_levelControlMacros()
{
    FMT_LOG_SET_LEVEL(Level::Error);
    LOG_SET_FLUSH_LEVEL(Level::Critical);

    TEST_ASSERT_EQUAL(static_cast<int>(Level::Error), static_cast<int>(FMT_LOG_GET_LEVEL()));
    TEST_ASSERT_EQUAL(static_cast<int>(Level::Critical), static_cast<int>(LOG_GET_FLUSH_LEVEL()));
    TEST_ASSERT_EQUAL(static_cast<int>(Level::Error), static_cast<int>(fmtlog::defaultLogger().getLevel()));
}

void test_flushMacroFlushesDefaultLogger()
{
    FMT_LOG_FLUSH();
    LOG_FLUSH();

    TEST_ASSERT_EQUAL(2, macroSink.flushes);
}

void test_flushLevelMacroFlushesDefaultLogger()
{
    FMT_LOG_SET_FLUSH_LEVEL(Level::Error);

    LOG_WARN("w");
    TEST_ASSERT_EQUAL(0, macroSink.flushes);
    LOG_ERROR("e");
    TEST_ASSERT_EQUAL(1, macroSink.flushes);
}

/*------------------------------------------------------------------------------
 * SETUP AND TEST RUNNER
 *----------------------------------------------------------------------------*/

void setUp(void)
{
    macroSink.reset();
    macroSink.setLevel(Level::Trace);
    macroSink.setFormatter(payloadFormatter());
    FMT_LOG_ADD_SINK(macroSink);
}

void tearDown(void)
{
    FMT_LOG_REMOVE_SINK(macroSink);
#if defined(ARDUINO)
    FMT_LOG_REMOVE_SERIAL_SINK(portA);
    FMT_LOG_REMOVE_SERIAL_SINK(portB);
#endif
    FMT_LOG_SET_LEVEL(Level::Trace);
    FMT_LOG_SET_FLUSH_LEVEL(Level::Off);
}

void runFileSinkTests();

void tests()
{
    RUN_TEST(test_levelNameLetter);
    RUN_TEST(test_levelNameShort);
    RUN_TEST(test_levelNameFull);
    RUN_TEST(test_levelNameNoneIsEmpty);
    RUN_TEST(test_levelNameOffIsEmpty);

    RUN_TEST(test_loggerStartsAtConfiguredLevels);
    RUN_TEST(test_loggerLevelFiltersMessages);
    RUN_TEST(test_loggerLevelOffDropsEverything);
    RUN_TEST(test_messageLevelOffIsNeverLogged);
    RUN_TEST(test_loggerShouldLog);
    RUN_TEST(test_loggerShouldLogRejectsOff);
    RUN_TEST(test_levelHelpersUseMatchingLevel);
    RUN_TEST(test_levelHelpersOmitSourceLocation);
    RUN_TEST(test_loggerFormatsPayloadArguments);
    RUN_TEST(test_formatFieldsAndEscapedBraces);
    RUN_TEST(test_formatSizedStrings);
#if defined(FMT_LOG_USE_ETL_FORMAT)
    RUN_TEST(test_formatEtlStrings);
    RUN_TEST(test_formatEtlNullPointer);
#if defined(ARDUINO)
    RUN_TEST(test_etlFormatsArduinoString);
#endif
#endif
#if defined(ARDUINO)
    RUN_TEST(test_formatArduinoStrings);
#endif
    RUN_TEST(test_logPassesMessageFieldsToSink);

    RUN_TEST(test_sinkLevelFiltersIndependentlyOfLogger);
    RUN_TEST(test_sinkLevelOffDropsEverything);
    RUN_TEST(test_sinkShouldLog);
    RUN_TEST(test_sinkShouldLogRejectsOff);
    RUN_TEST(test_basicSinkWritesAndFlushes);

    RUN_TEST(test_flushLevelFlushesAtOrAboveLevel);
    RUN_TEST(test_flushLevelOffNeverFlushes);
    RUN_TEST(test_flushReachesSinkThatFilteredMessage);
    RUN_TEST(test_filteredMessageDoesNotFlush);
    RUN_TEST(test_printDoesNotFlush);
    RUN_TEST(test_flushCallsEverySink);

    RUN_TEST(test_formatterEmptyPreambleHasNoSpace);
    RUN_TEST(test_formatterTimeMillis);
    RUN_TEST(test_formatterTimeHHMMSS);
    RUN_TEST(test_formatterTimeHHMMSSMS);
    RUN_TEST(test_formatterLevelLetter);
    RUN_TEST(test_formatterLevelShort);
    RUN_TEST(test_formatterLevelFull);
    RUN_TEST(test_formatterSourceFile);
    RUN_TEST(test_formatterSourceFileLine);
    RUN_TEST(test_formatterSourceFileLineFunction);
    RUN_TEST(test_formatterMissingFunctionFallsBackToFileLine);
    RUN_TEST(test_formatterEmptySourceIsOmitted);
    RUN_TEST(test_formatterFullPreambleOrder);
    RUN_TEST(test_formatterColorWrapsLine);
    RUN_TEST(test_formatterColorWithEmptyPreamble);
    RUN_TEST(test_formatterColorPerLevel);
    RUN_TEST(test_formatterColorForLevelOffIsReset);
    RUN_TEST(test_formatterStripsUnixDirectories);
    RUN_TEST(test_formatterStripsWindowsDirectories);
    RUN_TEST(test_formatterStripsMixedDirectories);
    RUN_TEST(test_formatterStripsOnlyLastExtension);
    RUN_TEST(test_formatterIgnoresDotsInDirectories);
    RUN_TEST(test_formatterKeepsFileWithoutExtension);
    RUN_TEST(test_formatterKeepsDotFileName);
    RUN_TEST(test_formatterSetOptionsChangesOutput);

    RUN_TEST(test_sinkUsesDefaultFormatter);
    RUN_TEST(test_setFormatterChangesSinkOutput);

#if defined(ARDUINO)
    RUN_TEST(test_printSinkUsesSelectedMutex);
    RUN_TEST(test_serialSinkIsSharedPerPort);
#endif
    runFileSinkTests();
    RUN_TEST(test_addSinkRejectsDuplicate);
    RUN_TEST(test_addSinkRejectsWhenFull);
    RUN_TEST(test_removeSinkDetaches);
    RUN_TEST(test_removeSinkAbsentReturnsFalse);
    RUN_TEST(test_removeSinkCompactsRemainingSinks);
    RUN_TEST(test_addSinkAfterRemoveAppendsLast);
    RUN_TEST(test_removeSinkFreesSlotWhenFull);

    RUN_TEST(test_printIgnoresLoggerAndSinkLevels);
    RUN_TEST(test_printWritesNoPreamble);
    RUN_TEST(test_printlnAppendsEol);
    RUN_TEST(test_printlnWithoutArgumentsWritesEol);
    RUN_TEST(test_printSingleValues);

    RUN_TEST(test_singleIntValue);
    RUN_TEST(test_singleCStringIsNotFormatString);
    RUN_TEST(test_writableCharBufferIsNotFormatString);
    RUN_TEST(test_constPointerObjectFormats);
    RUN_TEST(test_singleStdStringIsNotFormatString);
    RUN_TEST(test_singleValueLevelHelpers);
    RUN_TEST(test_stringLiteralOnlyLog);
    RUN_TEST(test_stringLiteralWithoutArgsIsPrintedVerbatim);

    RUN_TEST(test_longPayloadIsNotTruncated);
    RUN_TEST(test_longPrintlnIsNotTruncated);

    RUN_TEST(test_freeFunctionsReachDefaultLogger);
    RUN_TEST(test_defaultLoggerLogOverloads);
    RUN_TEST(test_fmtLogMacrosReachDefaultLogger);
    RUN_TEST(test_shortLogMacrosReachDefaultLogger);
    RUN_TEST(test_printMacrosReachDefaultLogger);
    RUN_TEST(test_macroSingleValue);
    RUN_TEST(test_macroRecordsSourceLocation);
    RUN_TEST(test_macroFilteredAtRuntimeWritesNothing);
    RUN_TEST(test_levelControlMacros);
    RUN_TEST(test_flushMacroFlushesDefaultLogger);
    RUN_TEST(test_flushLevelMacroFlushesDefaultLogger);
}

#if defined(ARDUINO)
void setup()
{
    // NOTE!!! Wait for >2 secs if board doesn't support software reset via Serial.DTR/RTS
    delay(4000);

    UNITY_BEGIN();
    tests();
    UNITY_END();
}

void loop()
{
}
#else
int main()
{
    UNITY_BEGIN();
    tests();
    return UNITY_END();
}
#endif
