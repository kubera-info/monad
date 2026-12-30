// ##########################################################################
// ### Copyright © Wlodzimierz O. Kubera. Licensed under the MIT License. ###
// ##########################################################################

// Me
#include "stdafx.h"
#include "AppArtTex.h"

// STD
#include <mdspan>

// Monad
#include "Pages/Page.h"
#include "Renderer/Tex.h"

using namespace std;

namespace Monad
{
    using namespace Files;
    using namespace Kernel;

    namespace App
    {
        using namespace Pages;

#pragma region TaskAndMemoryLookup
        TaskAndMemoryLookup::TaskAndMemoryLookup(
            VectorBytesArchive&& file) noexcept : ITask{false},
                                                  c_archiveBuffer{move(file)}
        {
            assert(!c_archiveBuffer.empty());
        }

        TaskAndMemoryLookup::TaskAndMemoryLookup(
            Kernel::VectorBytes&& file) noexcept : ITask{false},
                                                   m_bufferCPU{move(file)}
        {
            assert(!m_bufferCPU.empty());
        }

        void TaskAndMemoryLookup::Run()
        {
            if (!c_archiveBuffer.empty())
            {
                ScopeCounter const refCounter;
                c_archiveBuffer.Decompress(m_bufferCPU);
            }
        }

        size_t TaskAndMemoryLookup::GetColorIndex(
            float x,
            float y) const noexcept
        {
            size_t const
                xInd = static_cast<size_t>(static_cast<float>(GetWidth() - 1) * x),
                yInd = static_cast<size_t>(static_cast<float>(GetHeight() - 1) * y);
            /// <summary>
            /// Normalization for shader
            /// </summary>
            return mdspan(
                       reinterpret_cast<uint16_t const*>(&m_bufferCPU[sizeof Renderer::Textures::DDS]),
                       GetHeight(),
                       GetWidth())[yInd, xInd] >>
                   SHIFT;
        }

        uint32_t TaskAndMemoryLookup::GetWidth() const noexcept
        {
            return reinterpret_cast<Renderer::Textures::DDS const* const>(m_bufferCPU.data())->header.width;
        }

        uint32_t TaskAndMemoryLookup::GetHeight() const noexcept
        {
            return reinterpret_cast<Renderer::Textures::DDS const* const>(m_bufferCPU.data())->header.height;
        }

        VectorBytes const& TaskAndMemoryLookup::GetCPUBuffer() const noexcept
        {
            assert(!m_bufferCPU.empty());
            return m_bufferCPU;
        }

        void TaskAndMemoryLookup::ClearAndShrink() noexcept
        {
            if (!c_archiveBuffer.empty())
                m_bufferCPU.ClearAndShrink();
        }
#pragma endregion
    } // namespace App
} // namespace Monad