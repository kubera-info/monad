// ##########################################################################
// ### Copyright © Wlodzimierz O. Kubera. Licensed under the MIT License. ###
// ##########################################################################

#pragma once

// Platform
#include <Windows.h>

namespace Monad::System
{
    /// <summary>
    /// Lightweight RAII wrapper for Windows HANDLE.
    ///
    /// Purpose:
    ///  - Owns a Windows HANDLE
    ///  - Ensures proper release via CloseHandle()
    ///  - Designed mainly for global / system objects (mutexes, semaphores, etc.)
    /// </summary>
    struct SmartHandleGeneric
    {
        /// <summary>
        /// Constructs wrapper from an existing HANDLE.
        /// </summary>
        /// <param name="handle">Native Windows handle</param>
        SmartHandleGeneric(
            HANDLE handle = nullptr) noexcept;

        /// <summary>
        /// Releases the underlying handle (if any).
        /// </summary>
        virtual ~SmartHandleGeneric() = default;
        SmartHandleGeneric(SmartHandleGeneric const& source);
        SmartHandleGeneric& operator=(SmartHandleGeneric const& source);
        SmartHandleGeneric(SmartHandleGeneric&& source) noexcept;
        SmartHandleGeneric& operator=(SmartHandleGeneric&& source) noexcept;

        /// <summary>
        /// Implicit conversion to raw HANDLE.
        /// </summary>
        /// <returns>
        /// Native HANDLE value stored inside this object.
        /// </returns>
        operator HANDLE const() const noexcept;

        /// <summary>
        /// Checks whether handle is valid.
        /// </summary>
        /// <returns>
        /// <para>true → handle is non-null</para>
        /// <para>false → handle is null</para>
        /// </returns>
        operator bool() const noexcept;

        /// <summary>
        /// Releases the stored handle using CloseHandle().
        /// Safe to call multiple times.
        /// </summary>
        virtual void Close() noexcept = 0;

        HANDLE Detach() noexcept;

    protected:
        void Duplicate(SmartHandleGeneric const& source);

        /// <summary>
        /// Stored Windows handle.
        /// </summary>
        HANDLE m_handle;
    };

    struct SmartHandle : SmartHandleGeneric
    {
        using SmartHandleGeneric::SmartHandleGeneric;
        ~SmartHandle() override;
        void Close() noexcept override;
    };
} // namespace Monad::System
