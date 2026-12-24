// ##########################################################################
// ### Copyright © Wlodzimierz O. Kubera. Licensed under the MIT License. ###
// ##########################################################################

// Me
#include "stdafx.h"
#include "FontLoader.h"

// STD
#include <ranges>
#include <stdexcept>

// Monad
#include "__MonadFont.h"
#include "FontMeta.h"
#include "Files/XML.h"
#include "GUI/__MonadGUI.h"
#include "GUI/GUIMath.h"
#include "FontBuilder.h"

using namespace std;
using namespace DirectX;

namespace Monad::Fonts
{
    using namespace GUI;

    namespace
    {
        wstring const COUNT =
            L"count"s;

        wstring const SCALEH = L"scaleH"s,
                      SCALEW = L"scaleW"s,
                      LINE_HEIGHT = L"lnH"s;

        wstring const
            X = L"x"s,
            Y = L"y"s,
            WIDTH = L"w"s,
            HEIGHT = L"h"s,
            XOFFSET = L"xofs"s,
            YOFFSET = L"yofs"s,
            XADV = L"adv"s;

        wstring const
            FIRST = L"frst"s,
            SECOND = L"sec"s,
            AMOUNT = L"amt"s;

        wstring const
            BOLD_ATTR = L"b"s,
            ITALIC_ATTR = L"i"s;

        constexpr FONT_STYLES ToStyle(bool bold, bool italic) noexcept
        {
            size_t style = NORMAL;
            if (bold)
                style |= BOLD;
            if (italic)
                style |= ITALIC;

            return static_cast<FONT_STYLES>(style);
        }

        inline Fonts::Font::Char MakeCharacter(
            XMFLOAT2 const scale,
            XMFLOAT4 const& chunk,
            XMFLOAT2 const offset,
            float advance) noexcept
        {
            return {
                {chunk.x * scale.x, chunk.y * scale.y, chunk.z * scale.x, chunk.w * scale.y},
                {offset.x * scale.x, offset.y * scale.y},
                advance * scale.x};
        }

        struct XMLReaderFont final : private Files::XMLManager
        {
            StyleInFont const GetStyleInFont()
            {
                StyleInFont styleInFont;

                for (auto const& fontElement : m_rootOfDoc.m_nestedElements)
                {
                    if (fontElement.GetElementName() != L"fnt")
                        continue;

                    for (auto const& element : fontElement.m_nestedElements)
                    {
                        if (element.GetElementName() == L"inf")
                        {
                            styleInFont.m_boldFound |= element.GetBoolAttr(BOLD_ATTR);
                            styleInFont.m_italicFound |= element.GetBoolAttr(ITALIC_ATTR);
                        }
                    }
                }

                return styleInFont;
            }

            XMLReaderFont(
                IStream* xmlHolder,
                string const& fontName) : XMLManager{
                                              xmlHolder,
                                              {
#pragma region Angel Code BM Font
                                                  {L"fnt",
                                                   [](XMLElement const& tag, XMLManager* manager)
                                                   {
                                                       assert(manager);
                                                       auto& fontReader = static_cast<XMLReaderFont*>(manager)->m_parsedFontInfo;
                                                       XMFLOAT2 fontStyleOffset{.0f, .0f};
                                                       FONT_STYLES style = FONT_STYLES::NORMAL;
                                                       XMFLOAT2 scale{1.0f, 1.0f};

                                                       for (auto const& descendant : tag.m_nestedElements)
                                                           if (descendant.GetElementName() == L"cmn")
                                                           {
                                                               auto const scaleW = descendant.GetFloatAttr(SCALEW);
                                                               auto const scaleH = descendant.GetFloatAttr(SCALEH);
                                                               auto const lineHeight = descendant.GetFloatAttr(LINE_HEIGHT);
                                                               if (scaleW <= 0.0f || scaleH <= 0.0f)
                                                                   throw invalid_argument("Invalid font texture dimensions");
                                                               if (lineHeight <= 0.0f)
                                                                   throw invalid_argument("Invalid font line height");

                                                               scale = {
                                                                   (fontReader.m_styleInFont.m_boldFound ? CENTER : 1.0f) / scaleW,
                                                                   (fontReader.m_styleInFont.m_italicFound ? CENTER : 1.0f) / scaleH};
                                                               fontReader.SetFontScale(CENTER * lineHeight / scaleH);
                                                           }
                                                           else if (descendant.GetElementName() == L"inf")
                                                           {
                                                               bool bold = false, italic = false;
                                                               if (descendant.GetBoolAttr(BOLD_ATTR))
                                                               {
                                                                   bold = true;
                                                                   fontStyleOffset.x = CENTER;
                                                               }
                                                               if (descendant.GetBoolAttr(ITALIC_ATTR))
                                                               {
                                                                   italic = true;
                                                                   fontStyleOffset.y = CENTER;
                                                               }
                                                               style = ToStyle(bold, italic);
                                                           }
                                                           else if (descendant.GetElementName() == L"cs")
                                                           {
                                                               fontReader.m_metaChars[style].insert_range(
                                                                   descendant.m_nestedElements |
                                                                   views::transform(
                                                                       [&](XMLManager::XMLElement const& charElement)
                                                                       {
                                                                           return make_pair(charElement.GetCharAttr(Files::XML_ATTR_ID),
                                                                                            MakeCharacter(
                                                                                                scale,
                                                                                                {charElement.GetFloatAttr(X) + fontStyleOffset.x,
                                                                                                 charElement.GetFloatAttr(Y) + fontStyleOffset.y,
                                                                                                 charElement.GetFloatAttr(WIDTH),
                                                                                                 charElement.GetFloatAttr(HEIGHT)},
                                                                                                {charElement.GetFloatAttr(XOFFSET),
                                                                                                 charElement.GetFloatAttr(YOFFSET)},
                                                                                                charElement.GetFloatAttr(XADV)));
                                                                       }));
                                                           }
                                                           else if (descendant.GetElementName() == L"ks")
                                                           {
                                                               auto previousID{CHAR_NUL}; // This character is not allowed
                                                               Font::Char::MapKernings* charKernings(nullptr);
                                                               for (auto const& kernings : descendant.m_nestedElements)
                                                               {
                                                                   auto const currentID = kernings.GetCharAttr(FIRST);
                                                                   assert(CHAR_NUL != currentID);
                                                                   if (previousID != currentID)
                                                                       charKernings = &fontReader(
                                                                                           (previousID = currentID), style)
                                                                                           .m_kernings;
                                                                   charKernings->emplace(
                                                                       kernings.GetCharAttr(SECOND),
                                                                       kernings.GetFloatAttr(AMOUNT) * scale.x);
                                                               }
                                                           }
                                                   }}}},
                                          m_parsedFontInfo{Repositories::g_repositoryGeneric->m_dialogFonts.try_emplace(
                                                                                                               fontName,
                                                                                                               Font{})
                                                               .first->second}
#pragma endregion
            {
                m_parsedFontInfo.m_styleInFont = GetStyleInFont();
                Processor();
            }

        private:
            Font& m_parsedFontInfo;
        };
    } // namespace

    void LoadXMLFont(
        IStream* const xmlHolder,
        string const& fontName)
    {
        XMLReaderFont{
            xmlHolder,
            fontName};
    }
} // namespace Monad::Fonts
