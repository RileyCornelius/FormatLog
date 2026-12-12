#pragma once

#include <SdFat.h>
#include <type_traits>
#include "file_sink.h"

namespace fmtlog
{
    template <typename FileSystem>
    struct FileTraits<FileSystem, typename std::enable_if<
                                      std::is_base_of<FatVolume, FileSystem>::value ||
                                      std::is_base_of<ExFatVolume, FileSystem>::value ||
                                      std::is_base_of<FsVolume, FileSystem>::value>::type>
    {
        static auto openAppend(FileSystem &fs, const char *path)
            -> decltype(fs.open(path, O_WRONLY | O_CREAT | O_APPEND))
        {
            return fs.open(path, O_WRONLY | O_CREAT | O_APPEND);
        }
    };

} // namespace fmtlog
