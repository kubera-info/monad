// ##########################################################################
// ### Copyright © Wlodzimierz O. Kubera. Licensed under the MIT License. ###
// ##########################################################################

#pragma once

// Platform
#include <DirectXMath.h>

// CRT
#include <utility>

namespace Monad::Renderer
{
    /// <summary>
    /// Base class for all renderable monads.
    ///
    /// A monad represents a renderable object that may form a hierarchy
    /// </summary>
    struct First
    {
        First() noexcept = default;
        First(First const&) = default;
        First& operator=(First const&) = default;
        First(First&&) = default;
        First& operator=(First&&) = default;
        virtual ~First() = default;

        /// <summary>
        /// Entry point for rendering this monad.
        /// Called internally by the rendering pipeline.
        /// </summary>
        /// <param name="modelSpaceMatrix">
        /// Current transformation matrix inherited from parent monads.
        /// </param>
        void OnFrameRenderInternal(
            DirectX::XMFLOAT4X4 const& modelSpaceMatrix);

        /// <summary>
        /// Determines whether this monad should be rendered.
        /// </summary>
        virtual bool IsVisible() const noexcept;

        /// <summary>
        /// Allows modification of the transformation matrix
        /// before rendering.
        /// </summary>
        /// <param name="matrixToAlter">
        /// Matrix to be modified for this monad.
        /// </param>
        virtual void OnNewMatrix(
            DirectX::XMFLOAT4X4& matrixToAlter) const noexcept;
        /// <summary>
        /// Performs actual rendering of the monad.
        /// </summary>
        /// <param name="modelSpaceMatrix">
        /// Final transformation matrix for rendering.
        /// </param>

        virtual void OnFrameRender(
            DirectX::XMFLOAT4X4 const& modelSpaceMatrix) = 0;
        // virtual bool IsTemporary() const noexcept;
    };

    /// <summary>
    /// Helper class that applies a static transformation
    /// before rendering.
    /// </summary>
    template <typename R>
    struct CalculatePosition : R
    {
    protected:
        template <class... _Mappedty>
        CalculatePosition(
            DirectX::XMFLOAT4X4 const& staticSpace,
            _Mappedty&&... internalType) : R(std::forward<_Mappedty>(internalType)...),
                                           m_staticSpace{staticSpace}
        {}

        /// <summary>
        /// Multiplies the current transformation matrix
        /// by a predefined static matrix.
        /// </summary>
        void OnNewMatrix(
            DirectX::XMFLOAT4X4& matrixToAlter) const noexcept override
        {
            DirectX::XMStoreFloat4x4(
                &matrixToAlter,
                DirectX::XMLoadFloat4x4(&m_staticSpace) * DirectX::XMLoadFloat4x4(&matrixToAlter));
        }

    private:
        DirectX::XMFLOAT4X4 const m_staticSpace;
    };
} // namespace Monad::Renderer