// ##########################################################################
// ### Copyright © Wlodzimierz O. Kubera. Licensed under the MIT License. ###
// ##########################################################################

// Me
#include "stdafx.h"
#include "System/UniqueInstance.h"

// Monad
#include "Globals/__MonadGlobals.h"

namespace Monad::System
{
    /// <summary>
    /// Creates a named mutex used to detect whether another instance
    /// of the application is already running.
    ///
    /// If the mutex already exists or access is denied,
    /// the instance is treated as non-unique.
    /// </summary>
    SmartHandleAmIUnique::SmartHandleAmIUnique(LPCWSTR name) noexcept : SmartHandle(
                                                                            CreateMutexEx(
                                                                                nullptr, // default security
                                                                                name,    // unique global mutex name
                                                                                0,       // no special flags
                                                                                0        // default access
                                                                                ))
    {
        // If the mutex already exists or cannot be accessed,
        // this means another instance is already running.
        if (DWORD const isLastError = GetLastError();
            ERROR_ALREADY_EXISTS == isLastError || ERROR_ACCESS_DENIED == isLastError)
        {
            // Explicitly release and invalidate the handle.
            // This signals "not unique" to the caller.
            Close();
            m_handle = nullptr;
            OutputDebugStringW(
                L"SmartHandleAmIUnique(): Another instance is already running.");
        }
    }
} // namespace Monad::System