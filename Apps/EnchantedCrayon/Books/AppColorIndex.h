// ##########################################################################
// ### Copyright © Wlodzimierz O. Kubera. Licensed under the MIT License. ###
// ##########################################################################

#pragma once

// Platform
#include <DirectXMath.h>

// STD
#include <array>
#include <ranges>

// Monad
#include "Renderer/__MonadRenderer.h"
#include "Time/TimeLerp.h"

namespace Monad::App
{
    /// <summary>
    /// Maximum number of colors available in a single coloring palette.
    /// </summary>
    constexpr size_t ROWS_PALETTE_COUNT = 16384u, SHIFT = 2u;

    /// <summary>
    /// Represents a static color holder.
    /// Stores a single RGB color without animation or interpolation.
    /// </summary>
    struct ColorIndexGeneric
    {
        ColorIndexGeneric() noexcept;
        ColorIndexGeneric(
            DirectX::XMFLOAT3 const& newColor) noexcept;
        ~ColorIndexGeneric() = default;

        ColorIndexGeneric(ColorIndexGeneric const&) = delete;
        ColorIndexGeneric& operator=(ColorIndexGeneric const&) = delete;
        ColorIndexGeneric(ColorIndexGeneric&&) = delete;
        ColorIndexGeneric& operator=(ColorIndexGeneric&&) = delete;

        /// <summary>
        /// Sets the color directly.
        /// No interpolation or animation is applied.
        /// </summary>
        /// <param name="newColor">New RGB color value.</param>
        void AlterColor(
            DirectX::XMFLOAT3 const& newColor) noexcept;

        /// <summary>
        /// Checks whether the color is pure white.
        /// White is treated as a special state meaning "uncolored".
        /// </summary>
        /// <returns>True if the color equals GUI white.</returns>
        bool IsWhite() const noexcept;

        /// <summary>
        /// Stored RGB color value.
        /// </summary>
        DirectX::XMFLOAT3 m_newColor;
    };

    /// <summary>
    /// Animated color holder.
    /// Extends ColorIndexGeneric with smooth interpolation
    /// between old and new color values.
    /// </summary>
    struct ColorIndex final : ColorIndexGeneric, private Time::TimeLerp
    {
        ColorIndex() noexcept;
        ColorIndex(
            DirectX::XMFLOAT3 const& newColor) noexcept;
        ~ColorIndex() = default;

        ColorIndex(ColorIndex const&) = delete;
        ColorIndex& operator=(ColorIndex const&) = delete;
        ColorIndex(ColorIndex&&) = delete;
        ColorIndex& operator=(ColorIndex&&) = delete;

        /// <summary>
        /// Overrides the base method.
        /// Sets the color immediately without interpolation.
        /// This method is intentionally non-virtual for performance reasons.
        /// </summary>
        /// <param name="newColor">New color value.</param>
        void AlterColor(
            DirectX::XMFLOAT3 const& newColor) noexcept;

        /// <summary>
        /// Sets a new target color and starts interpolation
        /// if the value differs from the current one.
        /// </summary>
        /// <param name="newColor">Target RGB color.</param>
        void SetNewColor(
            DirectX::XMFLOAT3 const& newColor);

        /// <summary>
        /// Resets the color to the default GUI white.
        /// </summary>
        void ResetColor();

        /// <summary>
        /// Returns the current color value.
        /// The value may be interpolated depending on animation state.
        /// </summary>
        DirectX::XMFLOAT3 GetCurrentColor() const noexcept;

        void FlushColor();

    private:
        /// <summary>
        /// Previous color used as the start point for interpolation.
        /// </summary>
        DirectX::XMFLOAT3 m_oldColor;
    };

    /// <summary>
    /// Generic palette container for color indices.
    /// </summary>
    template <typename I>
    struct ArrayPalette final : std::array<I, ROWS_PALETTE_COUNT>
    {
        ArrayPalette() noexcept = default;
        ~ArrayPalette() = default;

        ArrayPalette(ArrayPalette const&) = delete;
        ArrayPalette(ArrayPalette&&) = delete;
        ArrayPalette& operator=(ArrayPalette&&) = delete;

        /// <summary>
        /// Copies color values from another palette-like container.
        /// </summary>
        template <typename S>
        ArrayPalette& operator=(
            S const& source) noexcept
        {
            static_assert(this->size() == source.size());
            for (auto [index, value] : *this | std::views::enumerate)
                value.AlterColor(
                    source[index].m_newColor);

            return *this;
        }

        /// <summary>
        /// Move-assignment variant.
        /// </summary>
        template <typename S>
        ArrayPalette& operator=(
            S&& source) noexcept
        {
            static_assert(this->size() == source.size());
            for (auto [index, value] : *this | std::views::enumerate)
                value.AlterColor(
                    source[index].m_newColor);

            return *this;
        }
    };

    /// <summary>
    /// Static color palette (no animation).
    /// Can be stored in user profile or presets.
    /// </summary>
    using ArrayColorsGeneric = ArrayPalette<ColorIndexGeneric>;

    /// <summary>
    /// Animated color palette.
    /// Used for smooth transitions when user changes colors.
    /// </summary>
    using ArrayColors = ArrayPalette<ColorIndex>;
} // namespace Monad::App