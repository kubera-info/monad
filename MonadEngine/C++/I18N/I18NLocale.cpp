// ##########################################################################
// ### Copyright © Wlodzimierz O. Kubera. Licensed under the MIT License. ###
// ##########################################################################

// Me
#include "stdafx.h"
#include "I18NLocale.h"

// STD
#include <ranges>
#include <type_traits>

using namespace std;

namespace Monad::I18N
{
    namespace
    {
        inline std::wstring GetCPPLocale(std::wstring pToken) noexcept
        {
            for (auto& ch : pToken)
                if (L'-' == ch)
                    ch = L'_';
            return pToken;
        }

        wstring GetDefaultLocaleName()
        {
            using LocaleName = wchar_t [LOCALE_NAME_MAX_LENGTH];
            LocaleName localeName;
            return GetCPPLocale(GetUserDefaultLocaleName(
                                    std::decay_t<LocaleName>(localeName),
                                    LOCALE_NAME_MAX_LENGTH)
                                    ? std::decay_t<LocaleName>(localeName)
                                    : DEFAULT_LANGUAGE);
        }

        /// <summary>
        /// Parses a locale name.
        /// </summary>
        /// <param name="localeName">The locale name to parse.</param>
        /// <param name="simplifiedLocaleNames">The vector of rules in regular expressions
        /// for choosing correct locale.</param>
        /// <returns>
        /// The computed locale value, based on VectorSimplifiedLocaleNames.
        /// </returns>
        wstring SimplifyLocaleName(
            wstring const& localeName,
            LocaleManager::VectorSimplifiedLocaleNames const& simplifiedLocaleNames)
        {
            if (auto const itLocale = std::ranges::find_if(
                    simplifiedLocaleNames,
                    [&localeName](auto const& eachLocale)
                    {
                        return regex_match(localeName, eachLocale.analyzer);
                    });
                itLocale != simplifiedLocaleNames.cend())
                return itLocale->targetLocale;
            return DEFAULT_LANGUAGE;
        }
    } // namespace

    LocaleManager::LocaleManager() : m_simplifiedLocaleNames{
                                         {wregex{LR"((^pl$)|(^.+\_PL$))"}, L"pl_PL"},
                                         {wregex{LR"((^ru$)|(^ru\_.+$))"}, L"ru_RU"},
                                         {wregex{LR"(^en\_GB$)"}, L"en_GB"}},
                                     m_applicationLocaleName(
                                         SimplifyLocaleName(
                                             GetDefaultLocaleName(),
                                             m_simplifiedLocaleNames))
    {}

    wstring const& LocaleManager::GetLocaleName() const noexcept
    {
        return m_applicationLocaleName;
    }

    void LocaleManager::SetLocaleName(
        wstring const& name)
    {
        m_applicationLocaleName = SimplifyLocaleName(
            name,
            m_simplifiedLocaleNames);
    }

    LocaleManager g_defaultLocaleManager;
} // namespace Monad::I18N