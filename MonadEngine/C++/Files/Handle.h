// ##########################################################################
// ### Copyright © Wlodzimierz O. Kubera. Licensed under the MIT License. ###
// ##########################################################################

#pragma once

// Platform
#include <shlwapi.h>

// Monad
#include "Kernel/Patterns.h"

namespace Monad::Files
{
    /// <summary>
    /// Smart handle for locating files.
    /// </summary>
    struct FileHandle
    {
        FileHandle(
            Kernel::VectorPath const& searchFolders);
        FileHandle(
            Kernel::VectorPath&& searchFolders) noexcept;
        FileHandle(FileHandle const& source) = default;
        FileHandle(FileHandle&& source) noexcept = default;
        FileHandle& operator=(FileHandle const& source) = default;
        FileHandle& operator=(FileHandle&& source) noexcept = default;
        FileHandle() = default;
        virtual ~FileHandle() = default;

        void Run();

    protected:
        virtual void OnFindFile(
            [[maybe_unused]] std::filesystem::path const& selectedFolder,
            [[maybe_unused]] WIN32_FIND_DATA findFileData)
        {}
        virtual void OnFindDirectory(
            [[maybe_unused]] std::filesystem::path const& selectedFolder,
            [[maybe_unused]] WIN32_FIND_DATA findFileData)
        {}
        virtual void OnNoFilesFound(
            [[maybe_unused]] std::filesystem::path const& selectedFolder);
        virtual void OnNoMoreFiles(
            [[maybe_unused]] std::filesystem::path const& selectedFolder);
        virtual void OnFindError(
            [[maybe_unused]] std::filesystem::path const& selectedFolder);

    private:
        Kernel::VectorPath m_searchFolders;
    };
} // namespace Monad::Files
