// ##########################################################################
// ### Copyright © Wlodzimierz O. Kubera. Licensed under the MIT License. ###
// ##########################################################################

#pragma once

// STD
#include <memory>

// Monad
#include "CommandList.h"
#include "__MonadRenderer.h"

struct DXSample;

namespace Monad::Renderer
{
    static_assert(sizeof DXGI_FORMAT == sizeof uint32_t);
    /// <summary>
    /// GPU mesh container.
    /// Holds vertex and index buffers together with their metadata.
    /// </summary>
    struct Mesh final
    {
        /// <summary>
        /// A mediator, gets various parameters, return vertices and indices
        /// </summary>
        struct MeshHelper final
        {
            friend Mesh;
            /// <summary>
            /// Constructs mesh data from a binary file.
            /// </summary>
            MeshHelper(
                Kernel::SpanConstBytes const& file);

            template <typename I>
            inline MeshHelper(
                I const& indices,
                Kernel::VectorBlock const& vertices) noexcept : m_indexSize{sizeof I::value_type},
                                                                m_vertexSize{static_cast<uint32_t>(vertices.c_blockSize)},
                                                                m_indices(
                                                                    reinterpret_cast<uint8_t const*>(indices.data()),
                                                                    indices.size() * sizeof I::value_type),
                                                                m_vertices(
                                                                    reinterpret_cast<uint8_t const*>(vertices.data()),
                                                                    vertices.size() * vertices.c_blockSize)
            {
                static_assert(
                    std::is_same_v<typename I::value_type, uint16_t> || std::is_same_v<typename I::value_type, uint32_t>,
                    "Indices must be uint16_t or uint32_t");
            }

            /// <summary>
            /// Constructs mesh data from index and vertex containers.
            /// </summary>
            template <typename I, typename V>
            inline MeshHelper(
                I const& indices,
                V const& vertices) noexcept : m_indexSize{sizeof I::value_type},
                                              m_vertexSize{sizeof V::value_type},
                                              m_indices(
                                                  reinterpret_cast<uint8_t const*>(indices.data()),
                                                  indices.size() * sizeof(I::value_type)),
                                              m_vertices(
                                                  reinterpret_cast<uint8_t const*>(vertices.data()),
                                                  vertices.size() * sizeof(V::value_type))
            {
                static_assert(
                    std::is_same_v<typename I::value_type, uint16_t> || std::is_same_v<typename I::value_type, uint32_t>,
                    "Indices must be uint16_t or uint32_t");
            }
            MeshHelper() = delete;
            MeshHelper(MeshHelper const&) = delete;
            MeshHelper& operator=(MeshHelper const&) = delete;
            MeshHelper(MeshHelper&&) = delete;
            MeshHelper& operator=(MeshHelper&&) = delete;

        private:
            inline uint32_t GetIndexCount() const noexcept;

            uint32_t m_indexSize, m_vertexSize;
            Kernel::SpanConstBytes m_indices, m_vertices;
        };

        Mesh();
        Mesh(
            MeshHelper const& meshDef,
            bool const release = true);
        Mesh(
            MeshName const& meshFilename);
        ~Mesh() = default;
        Mesh(Mesh const&) = default;
        Mesh& operator=(Mesh const&) = default;
        Mesh(Mesh&&) = default;
        Mesh& operator=(Mesh&&) = default;

        void SetBuffers(
            MeshHelper const& meshDef,
            GraphicsCommandList1& graphicsCommandList,
            bool wasInitialized = true);
        void Render() const noexcept;

    private:
        struct MeshInterfaces;
        // This shared ptr costs a small fortune,
        // however derives consistent data on all instances.
        std::shared_ptr<MeshInterfaces> m_interfaces;
    };
} // namespace Monad::Renderer