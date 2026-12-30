// ##########################################################################
// ### Copyright © Wlodzimierz O. Kubera. Licensed under the MIT License. ###
// ##########################################################################

// Me
#include "stdafx.h"
#include "AppArtBuilder.h"

// Platform
#include <Windows.h>
#include "resource.h"

// STD
#include <unordered_map>

// Monad
#include "AppSingleton.h"
#include "Renderer2D/__Monad2D.h"
#include "Kernel/BytesVector.h"
#include "System/ResourceLoader.h"
#include "Exceptions/Exceptions.h"

using namespace Monad::Renderer2D;
using Monad::Renderer::Textures::DDS;

namespace Monad::App
{
    namespace
    {
        struct VectorWords : Kernel::VectorBytes
        {
            VectorWords(size_t sizeOfDDS) : VectorBytes(sizeof(DDS) + sizeOfDDS)
            {
                auto const dds = System::ExtractResourceToMemory(IDX_ART_TEMPLATE, RT_RCDATA);
                assert(dds.size() == sizeof(DDS));
                memcpy(data(), dds.data(), sizeof(DDS));
            }

            void EmplaceBackWord(uint16_t word)
            {
                THROW_EXC_IFFALSE(
                    Exceptions::InvalidClass,
                    pos + sizeof(word) <= size(),
                    L"VectorWords::EmplaceBackWord: Buffer overflow");
                memcpy(data() + pos, &word, sizeof(word));
                pos += sizeof(word);
            }

            DDS& GetDDS() noexcept
            {
                return *reinterpret_cast<DDS*>(data());
            }

            size_t pos = sizeof(DDS);
        };
    } // namespace
    void LOADER_PNG(Files::TaskFileHolderGeneric& file)
    {
        Files::g_onceToLoadPNG.test_and_set();

        // Force name to avoid collisions with other resources.
        auto const filename = '$' + file.GetFilename();

        // Create decoder.
        PtrWICBitmap wicBitmap;
        g_singleton->m_2D.CreateWICBitmap(file.GetComIStreamTemp().Get(), wicBitmap);
        PtrWICBitmapLock wicBitmapLock;
        THROW_EXC_IFFAILED(
            Exceptions::InvalidClass,
            wicBitmap->Lock(
                nullptr,
                WICBitmapLockRead,
                &wicBitmapLock),
            L"IWICBitmap::Lock");
        uint32_t bufferSize = 0;
        WICInProcPointer bufferData = nullptr;
        THROW_EXC_IFFAILED(
            Exceptions::InvalidClass,
            wicBitmapLock->GetDataPointer(&bufferSize, &bufferData),
            L"WICInProcPointer::GetDataPointer");

        VectorWords colorBuffer(bufferSize);
        {
            THROW_EXC_IFFAILED(
                Exceptions::InvalidClass,
                wicBitmapLock->GetSize(&colorBuffer.GetDDS().header.width, &colorBuffer.GetDDS().header.height),
                L"IWICBitmapLock::GetSize");
            auto const bufferSizeColor = bufferSize / sizeof(uint32_t);
            std::unordered_map<uint32_t, uint16_t> colorDictionary{std::make_pair<uint32_t, uint16_t>(0xff000000, 0)};
            for (size_t texelId = 0; texelId < bufferSizeColor; ++texelId)
                colorBuffer.EmplaceBackWord(
                    colorDictionary.try_emplace(
                                       reinterpret_cast<uint32_t*>(bufferData)[texelId],
                                       static_cast<uint16_t>(colorDictionary.size() << SHIFT))
                        .first->second);
        }
        g_repository->m_memArts.Insert(
            filename,
            std::move(colorBuffer));
    }
} // namespace Monad::App
