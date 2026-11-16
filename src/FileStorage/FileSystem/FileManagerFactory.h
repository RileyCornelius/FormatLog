#pragma once

#include <type_traits>
#include "FileSystemTraits.h"
#include "Esp32FileManager.h"
#include "SdFatFileManager.h"

namespace fmtlog
{

template <typename TFileSystem, typename = void>
struct FileManagerFor
{
};

template <typename TFileSystem>
struct FileManagerFor<TFileSystem, typename std::enable_if<IsEsp32FileSystem<TFileSystem>::value>::type>
{
    using type = Esp32FileManager<TFileSystem>;
};

template <typename TFileSystem>
struct FileManagerFor<TFileSystem, typename std::enable_if<IsSdFatFileSystem<TFileSystem>::value>::type>
{
    using type = SdFatFileManager<TFileSystem>;
};

template <typename TFileSystem>
typename FileManagerFor<TFileSystem>::type createFileManager(TFileSystem &fs)
{
    return typename FileManagerFor<TFileSystem>::type(fs);
}

} // namespace fmtlog
