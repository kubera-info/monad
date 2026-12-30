// ##########################################################################
// ### Copyright © Wlodzimierz O. Kubera. Licensed under the MIT License. ###
// ##########################################################################

#pragma once

// Monad
#include "Pipeline.h"

namespace Monad::Renderer::Textures
{
#pragma region DDS
    /// <summary>
    /// A DDS file's specific struct
    /// </summary>
    struct DDS_PIXELFORMAT
    {
        uint32_t size;
        uint32_t flags;
        uint32_t fourCC;
        uint32_t RGBBitCount;
        uint32_t RBitMask;
        uint32_t GBitMask;
        uint32_t BBitMask;
        uint32_t ABitMask;
    };

    /// <summary>
    /// A DDS file's specific struct
    /// </summary>
    struct DDS_HEADER
    {
        uint32_t size;
        uint32_t flags;
        uint32_t height;
        uint32_t width;
        uint32_t pitchOrLinearSize;
        uint32_t depth; // only if DDS_HEADER_FLAGS_VOLUME is set in flags
        uint32_t mipMapCount;
        uint32_t reserved1[11];
        DDS_PIXELFORMAT ddspf;
        uint32_t caps;
        uint32_t caps2;
        uint32_t caps3;
        uint32_t caps4;
        uint32_t reserved2;
    };

    /// <summary>
    /// A DDS file's specific struct in DX10 and newer
    /// </summary>
    struct DDS_HEADER_DXT10
    {
        DXGI_FORMAT dxgiFormat;
        uint32_t resourceDimension;
        uint32_t miscFlag; // see D3D11_RESOURCE_MISC_FLAG
        uint32_t arraySize;
        uint32_t miscFlags2;
    };

    /// <summary>
    /// A full DDS header
    /// </summary>
    struct DDS
    {
        DWORD dwMagic;
        DDS_HEADER header;
        DDS_HEADER_DXT10 header10;
    };
#pragma endregion

    /// <summary>
    /// A class for a texture implementation
    /// </summary>
    struct Texture final
    {
        Texture() = default;
        Texture(
            D3D12_RESOURCE_DESC const& sourceFormat);
        Texture(
            uint32_t dx,
            uint32_t dy,
            DXGI_FORMAT format,
            D3D12_RESOURCE_FLAGS resourceFlags);
        Texture(
            OptionalUInt id,
            uint32_t dx,
            uint32_t dy,
            DXGI_FORMAT format,
            D3D12_RESOURCE_FLAGS resourceFlags,
            uint32_t sampleCount = 1,
            D3D12_RESOURCE_STATES resourceState = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE,
            D3D12_CLEAR_VALUE* clearValue = nullptr);
        Texture(
            uint32_t dx,
            DXGI_FORMAT format,
            D3D12_RESOURCE_FLAGS resourceFlags);
        Texture(
            ShaderResourceName const& filename);
        Texture(
            Kernel::SpanConstBytes const sourceDDS);
        void SetMe(
            ShaderConfigGeneric const* shaderConfig,
            Registers::INPUT_RESOURCE baseShaderRegister) const;

        template <typename V>
        void UpdateTexture1D(
            V const& source,
            ID3D12Resource* textureUploadHeap)
        {
            auto const sizeOfTexture = static_cast<LONG_PTR>(source.size() * sizeof(V::value_type));
            UpdateTextureInternal({source.data(),
                                   sizeOfTexture,
                                   sizeOfTexture},
                                  textureUploadHeap);
        }

        template <typename V>
        inline void UpdateTexture1D(
            V const& source,
            PtrResource const& textureUploadHeap)
        {
            UpdateTexture1D(
                source,
                textureUploadHeap.Get());
        }

        uint32_t GetOnHeapID() const noexcept;

        PtrResource m_resource;

    private:
        Texture(
            uint8_t const* source,
            size_t sourceSize);
        void CreateShaderResourceView(
            D3D12_RESOURCE_DESC const& resourceDesc);
        void UpdateTextureInternal(
            D3D12_SUBRESOURCE_DATA const& textureData,
            ID3D12Resource* textureUploadHeap);

        OptionalUInt m_onHeapID;
    };
} // namespace Monad::Renderer::Textures