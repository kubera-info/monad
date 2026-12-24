// ##########################################################################
// ### Copyright © Wlodzimierz O. Kubera. Licensed under the MIT License. ###
// ##########################################################################

// Me
#include "stdafx.h"
#include "MeshOpt.h"

// Monad
#include "Exceptions/__MonadException.h"

namespace Monad::Renderer
{
    namespace
    {
        template <typename I>
        OptimizedMesh<I> OptimizeMeshInternal(
            std::span<I> const& sourceIndices,
            Kernel::SpanBlock const& sourceVertices,
            bool const omitPosition3 = false)
        {
            // 1. Deduplication
            std::vector<uint32_t> remap(sourceVertices.c_blocks);
            size_t const newVertexCount = meshopt_generateVertexRemap(
                remap.data(),
                sourceIndices.data(), sourceIndices.size(),
                sourceVertices.c_data, sourceVertices.c_blocks, sourceVertices.c_blockSize);

            OptimizedMesh<I> out{.m_indices = Kernel::VectorNoCtor<I>(sourceIndices.size()), .m_vertices{sourceVertices.c_blockSize, newVertexCount}};

            meshopt_remapIndexBuffer(
                out.m_indices.data(), sourceIndices.data(), sourceIndices.size(), remap.data());
            meshopt_remapVertexBuffer(
                out.m_vertices.data(), sourceVertices.c_data, sourceVertices.c_blocks, sourceVertices.c_blockSize, remap.data());

            // 2. Vertex cache
            meshopt_optimizeVertexCache(
                out.m_indices.data(), out.m_indices.data(), sourceIndices.size(), newVertexCount);

            // 3. Overdraw
            if (!omitPosition3)
                meshopt_optimizeOverdraw(
                    out.m_indices.data(), out.m_indices.data(), sourceIndices.size(),
                    static_cast<float*>(out.m_vertices.data()), newVertexCount, sourceVertices.c_blockSize,
                    1.05f);

            // 4. Vertex fetch
            meshopt_optimizeVertexFetch(
                out.m_vertices.data(), out.m_indices.data(), sourceIndices.size(),
                out.m_vertices.data(), newVertexCount, sourceVertices.c_blockSize);

            return out;
        }
    } // namespace

    OptimizedMesh<uint16_t> OptimizeMesh(
        Kernel::SpanIndices16 const& sourceIndices,
        Kernel::SpanBlock const& sourceVertices,
        bool const omitPosition3)
    {
        return OptimizeMeshInternal(sourceIndices, sourceVertices, omitPosition3);
    }

    OptimizedMesh<uint32_t> OptimizeMesh(
        Kernel::SpanIndices32 const& sourceIndices,
        Kernel::SpanBlock const& sourceVertices,
        bool const omitPosition3)
    {
        return OptimizeMeshInternal(sourceIndices, sourceVertices, omitPosition3);
    }
} // namespace Monad::Renderer