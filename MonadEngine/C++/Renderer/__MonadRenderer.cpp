// ##########################################################################
// ### Copyright © Wlodzimierz O. Kubera. Licensed under the MIT License. ###
// ##########################################################################

// Me
#include "stdafx.h"
#include "__MonadRenderer.h"

// Monad
#include "Core/DXSample.h"

namespace Monad::Renderer
{
    uint32_t g_frameIndex = 0;

    VectorBytesBytecode::VectorBytesBytecode(
        VectorBytes&& source) noexcept : VectorBytes{move(source)}
    {}

    VectorBytesBytecode::operator D3D12_SHADER_BYTECODE() const noexcept
    {
        return {
            data(),
            size()};
    }

    ConfigVS::ConfigVS(VectorBytesBytecode vs, std::string il) : m_vs{vs},
                                                                 c_il{il}
    {}

    ConfigVS::operator D3D12_SHADER_BYTECODE() const noexcept
    {
        return m_vs;
    }

    ConfigVS::operator D3D12_INPUT_LAYOUT_DESC() const
    {
        return g_dxSample->c_inputLayouts.GetInputLayoutDesc(c_il);
    }

    static_assert(static_cast<size_t>(Registers::CONSTANT_BUFFER::B13) + 1 == D3D12_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT);
    static_assert(static_cast<size_t>(Registers::INPUT_RESOURCE::T127) + 1 == D3D12_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT);
    static_assert(static_cast<size_t>(InputLayout::SEMANTIC_INDEX::SI31) + 1 == D3D12_IA_VERTEX_INPUT_STRUCTURE_ELEMENT_COUNT);
} // namespace Monad::Renderer

TechniqueName operator""_technique(char const* literal, std::size_t sizeOfString)
{
    return TechniqueName{{literal, sizeOfString}};
}

FXName operator""_fx(char const* literal, std::size_t sizeOfString)
{
    return FXName{{literal, sizeOfString}};
}

VertexShaderName operator""_vertexShader(char const* literal, std::size_t sizeOfString)
{
    return VertexShaderName{{literal, sizeOfString}};
}

PixelShaderName operator""_pixelShader(char const* literal, std::size_t sizeOfString)
{
    return PixelShaderName{{literal, sizeOfString}};
}

ConstantBufferName operator""_constantBuffer(char const* literal, std::size_t sizeOfString)
{
    return ConstantBufferName{{literal, sizeOfString}};
}

ShaderResourceName operator""_shaderResource(char const* literal, std::size_t sizeOfString)
{
    return ShaderResourceName{{literal, sizeOfString}};
}

MeshName operator""_mesh(char const* literal, std::size_t sizeOfString)
{
    return MeshName{{literal, sizeOfString}};
}