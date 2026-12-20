// ##########################################################################
// ### Copyright © Wlodzimierz O. Kubera. Licensed under the MIT License. ###
// ##########################################################################

// Me
#include "stdafx.h"
#include "LookAndFeel.h"

// Monad
#include "__MonadGUI.h"
#include "Renderer/__MonadRenderer.h"
#include "Input/Cursor.h"
#include "Kernel/Templates.h"

using namespace DirectX;

namespace Monad::GUI
{
    using namespace Input;
    using namespace Kernel;
    using namespace Renderer;

    IconicStyleGeneric::IconicStyleGeneric(
        MeshStyle const& style,
        XMFLOAT3 const& rgb,
        Audio::RandomJingle const& clicksSounds,
        VectorResourceNames const& icons) : c_style{style},
                                            c_rgb{rgb},
                                            c_clicksSounds{clicksSounds},
                                            c_icons{icons}
    {}

    // ---------------------------------------------------------------------
    // Predefined mesh styles used by GUI elements
    // ---------------------------------------------------------------------

    MeshStyle const
        CIRCULAR_STYLE{
            [](XMFLOAT4 const& positionOfCenter) noexcept
            {
                // Circular hit-test based on cursor distance
                XMFLOAT2 const v1(g_cursorPos.x, g_cursorPos.y);
                XMFLOAT2 const v2(positionOfCenter.x, positionOfCenter.y);

                float distance;
                XMStoreFloat(
                    &distance,
                    XMVector2Length(
                        XMVectorSubtract(
                            XMLoadFloat2(&v1),
                            XMLoadFloat2(&v2))));

                return distance <= positionOfCenter.z;
            },
            "circullar_button"_mesh,
            "iconic"_technique},

        ONE_COLOR_STYLE{
            [](XMFLOAT4 const& positionOfCenter) noexcept
            {
                // Rectangular hit-test
                return Between(
                           positionOfCenter.x - positionOfCenter.z,
                           positionOfCenter.x + positionOfCenter.z,
                           g_cursorPos.x) &&
                       Between(
                           positionOfCenter.y - positionOfCenter.w,
                           positionOfCenter.y + positionOfCenter.w,
                           g_cursorPos.y);
            },
            "push_button"_mesh,
            "color_button"_technique},

        FLAG_STYLE{
            [](XMFLOAT4 const& positionOfCenter) noexcept
            {
                // Wider horizontal hit area for flag buttons
                return Between(
                           positionOfCenter.x - positionOfCenter.z * 2.0f,
                           positionOfCenter.x + positionOfCenter.z * 2.0f,
                           g_cursorPos.x) &&
                       Between(
                           positionOfCenter.y - positionOfCenter.w,
                           positionOfCenter.y + positionOfCenter.w,
                           g_cursorPos.y);
            },
            "flag_button"_mesh,
            "flag"_technique};

    // ---------------------------------------------------------------------
    // IconicStyle © base style for icon-based GUI buttons
    // ---------------------------------------------------------------------

    IconicStyle::IconicStyle(
        MeshStyle const& style,
        Audio::RandomJingle const& clicksSounds,
        VectorResourceNames const& icons) : IconicStyleGeneric{
                                                style,
                                                GUI_WHITE,
                                                clicksSounds,
                                                icons}
    {}

    IconicStyle::IconicStyle(
        XMFLOAT3 const& rgb,
        Audio::RandomJingle const& clicksSounds,
        VectorResourceNames const& icons) : IconicStyleGeneric{
                                                CIRCULAR_STYLE,
                                                rgb,
                                                clicksSounds,
                                                icons}
    {}

    IconicStyle::IconicStyle(
        XMFLOAT3 const& rgb,
        VectorResourceNames const& icons) : IconicStyle{
                                                rgb,
                                                {JINGLE_FOCUS},
                                                icons}
    {}

    IconicStyle::IconicStyle(
        VectorResourceNames const& icons) : IconicStyle{
                                                GUI_CHECKBOX_COLOR,
                                                icons}
    {}

    IconicStyle::IconicStyle(
        ShaderResourceName const& flag) : IconicStyle{
                                              FLAG_STYLE,
                                              {JINGLE_FOCUS},
                                              {flag}}
    {}
} // namespace Monad::GUI