// ##########################################################################
// ### Copyright © Wlodzimierz O. Kubera. Licensed under the MIT License. ###
// ##########################################################################

// Me
#include "stdafx.h"
#include "__MonadSystem.h"

// STL
#include <stdexcept>

namespace Monad::System
{
    /// <summary>
    /// Lightweight RAII wrapper for Windows HANDLE.
    /// Automatically closes the handle when leaving scope.
    /// </summary>
    SmartHandleGeneric::SmartHandleGeneric(
        HANDLE handle) noexcept : m_handle(handle)
    {}

    SmartHandleGeneric::SmartHandleGeneric(SmartHandleGeneric&& source) noexcept : SmartHandleGeneric(source.Detach())
    {}

    SmartHandleGeneric& SmartHandleGeneric::operator=(SmartHandleGeneric&& source) noexcept
    {
        if (source != this)
        {
            Close();
            m_handle = source.Detach();
        }
        return *this;
    }

    void SmartHandleGeneric::Duplicate(SmartHandleGeneric const& source)
    {
        if (source)
        {
            if (FALSE == DuplicateHandle(GetCurrentProcess(), source.m_handle,
                                         GetCurrentProcess(), &m_handle,
                                         0, FALSE, DUPLICATE_SAME_ACCESS))
                throw std::runtime_error("Cannot duplicate handle");
        }
    }

    SmartHandleGeneric::SmartHandleGeneric(SmartHandleGeneric const& source) : m_handle(nullptr)
    {
        Duplicate(source);
    }

    SmartHandleGeneric& SmartHandleGeneric::operator=(SmartHandleGeneric const& source)
    {
        if (&source != this)
        {
            Close();
            Duplicate(source);
        }
        return *this;
    }

    SmartHandleGeneric::operator HANDLE const() const noexcept
    {
        return m_handle;
    }

    SmartHandleGeneric::operator bool() const noexcept
    {
        return nullptr != m_handle;
    }

    HANDLE SmartHandleGeneric::Detach() noexcept
    {
        auto handle = m_handle;
        m_handle = nullptr;
        return handle;
    }

    SmartHandle::~SmartHandle()
    {
        Close();
    }

    void SmartHandle::Close() noexcept
    {
        if (operator bool())
            if (FALSE == CloseHandle(m_handle))
                OutputDebugStringW(
                    L"CloseHandle() failed");
        m_handle = nullptr;
    }
} // namespace Monad::System
