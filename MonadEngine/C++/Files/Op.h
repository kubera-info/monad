// ##########################################################################
// ### Copyright © Wlodzimierz O. Kubera. Licensed under the MIT License. ###
// ##########################################################################

#pragma once

// Platform
#include <securitybaseapi.h>

// STD
#include <filesystem>

// Monad
#include "__MonadFile.h"
#include "System/__MonadSystem.h"
#include "Exceptions/Exceptions.h"
#include "Kernel/BytesVector.h"

namespace Monad::Files
{
    struct Security
    {
        Security();

        SECURITY_DESCRIPTOR m_sd;
        SECURITY_ATTRIBUTES m_sa;
    } extern g_security;

    struct MONAD_CREATEFILE2_EXTENDED_PARAMETERS
    {
        DWORD dwFileAttributesAndFlags;
        LPSECURITY_ATTRIBUTES lpSecurityAttributes = nullptr;
    } extern g_writeParameters,
        g_safeAccessParameters;

    /// <summary>
    /// A class that can read or Write a whole file
    /// </summary>
    struct SmartHandleFile : System::SmartHandle
    {
        using SmartHandle::SmartHandle;

        using OptionalSize = std::optional<uint32_t>;

        SmartHandleFile(
            std::filesystem::path const& path,
            DWORD dwDesiredAccess,
            DWORD dwShareMode,
            LPSECURITY_ATTRIBUTES lpSecurityAttributes,
            DWORD dwCreationDisposition,
            DWORD dwFlagsAndAttributes);
        uint32_t FileSize() const;

        void Read(
            Kernel::VectorBytes& buffer,
            OptionalSize optionalBegin = std::nullopt,
            OptionalSize optionalSize = std::nullopt) const;

        template <typename V>
        void Write(
            V const& buffer,
            OptionalSize optionalBegin = std::nullopt,
            OptionalSize optionalSize = std::nullopt) const
        {
            // OnZipBomb(buffer); do not validate itself
            uint32_t const begin = optionalBegin ? *optionalBegin : 0u;
            size_t const availableSize =
                buffer.size() * sizeof(typename V::value_type);
            size_t const size = optionalSize
                                    ? static_cast<size_t>(*optionalSize)
                                    : availableSize;

            if (begin > availableSize || size > availableSize - begin || size > 0xffffffffULL)
                THROW_EXC(Exceptions::OutOfRange, HRESULT_FROM_WIN32(ERROR_NOT_ENOUGH_MEMORY), L"Write File")

            DWORD bytesWritten = 0;
            BOOL const written = ::WriteFile(
                m_handle,
                reinterpret_cast<uint8_t const*>(buffer.data()) + begin,
                static_cast<DWORD>(size),
                &bytesWritten,
                nullptr);

            if (FALSE == written || bytesWritten != static_cast<DWORD>(size))
                THROW_EXC_GETLASTERROR(Exceptions::IOError, L"Write File")
        }

        template <typename TWR>
            requires std::is_standard_layout_v<TWR> && std::is_trivial_v<TWR>
        void WriteType(TWR const& variable)
        {
            Write(std::span(reinterpret_cast<char const*>(&variable), sizeof(variable)));
        }

        void SetFilePointerToBegin();

    private:
        template <typename V>
        static void OnZipBomb(
            V const& buffer)
        {
            if (buffer.size() * sizeof(V::value_type) > ZIP_BOMB_RANGE_SIZE)
                THROW_EXC(
                    Exceptions::FileDamaged,
                    HRESULT_FROM_WIN32(ERROR_FILE_TOO_LARGE),
                    L"Pack Bomb #2");
        }

        std::filesystem::path m_path;
    };

    void RenameFileForBackup(std::filesystem::path const& filename);
} // namespace Monad::Files