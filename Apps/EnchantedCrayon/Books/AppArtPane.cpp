// ##########################################################################
// ### Copyright © Wlodzimierz O. Kubera. Licensed under the MIT License. ###
// ##########################################################################

// Me
#include "stdafx.h"
#include "AppArtPane.h"

// Monad
#include "AppSingleton.h"
#include "AppConstantBuffers.h"
#include "Kernel/Format.h"

using namespace DirectX;
using namespace std;

namespace Monad
{
    using namespace Input;
    using namespace Kernel;
    using namespace Renderer;
    using namespace Repositories;

    namespace App
    {
        namespace
        {
            constexpr float
                PREVIEW_HEIGHT = 0.3875f,
                PREVIEW_WIDTH = PREVIEW_HEIGHT * A4_LANDSCAPE_RATIO;
        }
#pragma region ShaderArtGeneric
        ShaderArtGeneric::ShaderArtGeneric(
            ArrayColors& colors,
            std::string const& palette,
            XMFLOAT4 const& paneRect) : ShaderTextured{
                                            "raw_tex"_technique,
                                            {{STAGE_MODES::STAGE_MODE_WORLD, T2_ART, ShaderResourceName(GHOST)}},
                                            InputLayout::MeshBuilderArtPane{
                                                paneRect,
                                                0.0,
                                                1.0}
                                                .Commit(false)},
                                        m_colors{colors},
                                        m_paletteName{palette},
                                        c_paneRect{paneRect}
        {}

        void ShaderArtGeneric::SetArt(Repository::ConstArtIterator const art)
        {
            m_shaderConfig.at(STAGE_MODES::STAGE_MODE_WORLD).m_textures[T2_ART] = g_repository->GetArtTexture(art);

            m_colors = art->second.m_palette;
        }

        void ShaderArtGeneric::OnComputePerWorldFrame(XMFLOAT4X4 const& modelSpaceMatrix)
        {
            Super::OnComputePerWorldFrame(modelSpaceMatrix);

            g_repository->m_shaderResources.GetMember(m_paletteName).SetMe(GetCurrentConfig().m_config, T3_PALETTE);
        }
#pragma endregion

#pragma region ShaderArtPreview
        ShaderArtPreview::ShaderArtPreview(
            ArrayColors& colors,
            std::string const& palette) : ShaderArtGeneric{
                                              colors,
                                              palette,
                                              {-PREVIEW_WIDTH,
                                               -PREVIEW_HEIGHT,
                                               PREVIEW_WIDTH,
                                               PREVIEW_HEIGHT}}
        {}

        void ShaderArtPreview::SetHorizontalRange(
            double const start,
            double const end)
        {
            if (start != m_start || end != m_end)
            {
                m_start = start;
                m_end = end;

                m_mesh.SetBuffers(
                    InputLayout::MeshBuilderArtPane{
                        c_paneRect,
                        m_start,
                        m_end}
                        .GetSettings(),
                    g_dxSample->m_commandList);
            }
        }
#pragma endregion

#pragma region ShaderArtPreviewSecond
        bool ShaderArtPreviewSecond::IsVisible() const noexcept
        {
            return g_combineFullRequirements->m_artSelectionDialog.m_currentArt.IsRunning();
        }
#pragma endregion

#pragma region ShaderTex2Pane
        ShaderTex2Pane::ShaderTex2Pane(
            ArrayColors& colors,
            std::string const& palette,
            XMFLOAT4 const& dialogFrame) : ShaderArtGeneric{
                                               colors,
                                               palette,
                                               dialogFrame},
                                           Clickable{
                                               "game"_pageNo,
                                               {"paint1"_cue,
                                                "paint2"_cue}},
                                           c_size{
                                               -1.0f / (dialogFrame.z - dialogFrame.x),
                                               -1.0f / (dialogFrame.w - dialogFrame.y)},
                                           c_offset{
                                               -dialogFrame.z,
                                               -dialogFrame.w}
        {
            EventPointerUpStub::Register();
        }

        void ShaderTex2Pane::OnClick() noexcept
        {
            g_singleton->m_d3dSingleton->m_world->SetNewColor(
                (g_cursorPos.x + c_offset.x) * c_size.x,
                (g_cursorPos.y + c_offset.y) * c_size.y);
        }

        bool ShaderTex2Pane::OnPointerUpStub()
        {
            if (IsInRegion() && g_colorClicked)
            {
                PlayClickJingle();
                OnClick();
                return false; // Found
            }
            return true;
        }

        bool ShaderTex2Pane::OnRegion() const noexcept
        {
            return Between(
                       c_paneRect.x,
                       c_paneRect.z,
                       g_cursorPos.x) &&
                   Between(
                       c_paneRect.y,
                       c_paneRect.w,
                       g_cursorPos.y);
        }
#pragma endregion
    } // namespace App
} // namespace Monad