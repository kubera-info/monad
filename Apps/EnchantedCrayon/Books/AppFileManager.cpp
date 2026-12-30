// ##########################################################################
// ### Copyright © Wlodzimierz O. Kubera. Licensed under the MIT License. ###
// ##########################################################################

// Me
#include "stdafx.h"
#include "AppFileManager.h"

// Monad
#include "__App.h"
#include "AppArtBuilder.h"
#include "AppSingleton.h"
#include "Globals/__MonadGlobals.h"
#include "AppXMLProfile.h"
#include "Files/__MonadFile.h"
#include "Files/Handle.h"
#include "Fonts/FontLoader.h"
#include "Kernel/ComManager.h"
#include "Pages/Page.h"
#include "System/Parameter.h"
#include "Repository/Repo.h"
#include "Tools/Convert.h"

using namespace std;
namespace fs = filesystem;

namespace Monad::App
{
    using namespace Files;
    using namespace Kernel;
    using namespace Pages;
    using namespace Repositories;
    using namespace System;
    using namespace Tools;

    namespace
    {
        auto const LOADER_ART = [](TaskFileHolderGeneric& file)
        {
            if (file.c_path.extension() == ".png")
                g_onceToLoadPNG.test_and_set();
            g_repository->m_memArts.Insert(
                file.GetFilename(),
                move(file.m_archiveBuffer));
        };

        // Removes a file or directory without throwing exceptions
        void Remove(fs::path const& path) noexcept
        {
            error_code ec;
            fs::remove(path, ec);
        }

        // Removes legacy profile formats and related files
        void RemoveModernPack(fs::path const& path)
        {
            auto const profileDir = GetFolderAppDocumentsSettings(
                path);
            Remove(profileDir / "profile.monad-db");
            Remove(profileDir / "profile.monad-dbf");
            Remove(profileDir / "profile.monad$dbf");
            Remove(profileDir / "profile.monad-dbf~");
            Remove(profileDir / "profile.monad$dbf~");
            Remove(profileDir);
        }

        /// <summary>
        /// Base asset directories used by the application.
        /// </summary>
        Files::Path const
            FOLDER_BOOT2{DummyFolderParameter{}, "Boot2"},
            FOLDER_EMOJI{DummyFolderParameter{}, "Emoji"},
            FOLDER_STREAM{DummyFolderParameter{}, "Stream"},
            FOLDER_LOGO{DummyFolderParameter{}, "Logo"},
            FOLDER_ART{DummyFolderParameter{}, "Art"},
            FOLDER_AUTO{DummyFolderParameter{}, "Auto"},
            FOLDER_BOOT2_WALLPAPER{
                FOLDER_BOOT2 /
                VectorRandom<string>{"0", "1", "2"}.GetRandomString()};
        /// <summary>
        /// Runtime-dependent asset directories
        /// (quality level, language, etc.).
        /// </summary>
        Files::Path
            m_folderBoot2Quality,
            m_folderStreamI18N,
            m_folderAutoQuality;
    } // namespace

    // ---------------------------------------------------------------------
    // TaskFileSearcher
    // ---------------------------------------------------------------------
    // Responsible for scanning application directories and loading
    // resources such as textures, sounds, fonts, shaders and profiles.
    // ---------------------------------------------------------------------

    TaskFileSearcher::TaskFileSearcher() : TaskFileSearcherGeneric{
                                               {{L".monad$snd"s, LOADER_PCM},
                                                {L".monad$stm"s, LOADER_MP3},
                                                {L".mp3"s, LOADER_MP3},
                                                {L".monad$msh"s, LOADER_MESH},
                                                {L".monad$dbf"s, [](TaskFileHolderGeneric& file)
                                                 {
                                                     LoadXMLProfile(file.GetComIStreamTemp().Get());
                                                 }},
                                                {L".monad$fnt"s, LOADER_FONT},
                                                {L".monad$tex"s, LOADER_TEX},
                                                {EXT_ART, LOADER_ART},
                                                {EXT_PNG, LOADER_PNG},
                                                {L".monad$vsi"s, LOADER_VS_IL},
                                                {L".monad$pxs"s, LOADER_PS},
                                                {L".monad$lob"s, LOADER_DUMMY}},
                                               g_singleton->m_cipher,
                                               g_singleton->m_threadPool}
    {
        // Initialize shader resource view count
        g_shaderResourceViewCount = SetShaderResourceViewsCount();

        // Cleanup of legacy profile directories
        {
            RemoveModernPack(L"1.0");
            RemoveModernPack(L"4.2.0");
            RemoveModernPack(L"4.6.5");
            RemoveModernPack(L"4.8.2");
            RemoveModernPack(L"4.8.3");
            RemoveModernPack(L"5.0.0");
            RemoveModernPack(L"6.0.2");
            RemoveModernPack(L"6.0.6");
        }

        g_profilePath = GET_FOLDER_DOCUMENT / PROFILE_FILENAME;
    }
    // Sets runtime-dependent resource paths
    void TaskFileSearcher::SetPaths()
    {
        m_folderBoot2Quality = FOLDER_BOOT2 / g_applied.GetStringRendererQuality();
        m_folderStreamI18N = FOLDER_STREAM / I18N::g_defaultLocaleManager.GetLocaleName();
        m_folderAutoQuality = FOLDER_AUTO / g_applied.GetStringRendererQuality();
    }
    // Executes file scanning depending on the current application state
    void TaskFileSearcher::Run()
    {
        using InitializerListPaths = initializer_list<fs::path>;
        VectorPath searchPaths;

        switch (g_fileManagerState)
        {
        case FILE_MAN_STATE_LOAD_BOOT: {
            g_fileManagerState = RUN_BOOT;
            searchPaths.emplace_back(
                GetFolderAppDocumentsSettings(L"Streams") / "*.mp3");
            break;
        }
        case LOAD_BOOT_CUSTOM_AUDIO: {
            if (!g_onceToLoadMP3.test())
            {
                g_fileManagerState = RUN_BOOT_CUSTOM_AUDIO;
                searchPaths.emplace_back(
                    FOLDER_STREAM / "*.monad$stm");
                break;
            }
        }
        case LOAD_BOOT_DX: {
            g_fileManagerState = RUN_BOOT_DX;
            searchPaths.assign_range<InitializerListPaths>({FOLDER_BOOT2 / WILDCARD,
                                                            FOLDER_BOOT2_WALLPAPER / WILDCARD,
                                                            m_folderBoot2Quality / WILDCARD,
                                                            GetFontPath(Fonts::FONT_CENTURY_GOTHIC)});
            break;
        }
        case LOAD_CUSTOM_SKETCHES:
            if (!g_onceToLoadPNG.test())
            {
                g_fileManagerState = RUN_CUSTOM_SKETCHES;
                searchPaths.emplace_back(GetFolderAppDocumentsSettings(L"Sketches") / L"*.png");
                break;
            }
        case LOAD_ALL: {
            g_fileManagerState = RUN_ALL;
            searchPaths.assign_range<InitializerListPaths>({FOLDER_LOGO / WILDCARD,
                                                            FOLDER_AUTO / WILDCARD,
                                                            m_folderAutoQuality / WILDCARD,
                                                            GetFontPath(Fonts::FONT_TIMES_NEW_ROMAN)});

            if (static SingleCall bOnceToLoad; !bOnceToLoad.test_and_set())
            {
                searchPaths.append_range<InitializerListPaths>({m_folderStreamI18N / WILDCARD,
                                                                FOLDER_STREAM / L"*.monad$snd"});
                if (!g_onceToLoadPNG.test())
                    searchPaths.append_range<InitializerListPaths>({FOLDER_ART / WILDCARD});
            }
            else if (Pages::g_langChanged2)
            {
                searchPaths.emplace_back(
                    m_folderStreamI18N / WILDCARD);
                Pages::g_langChanged2 = false;
            }
            break;
        }
        case LOAD_PROFILE: {
            g_fileManagerState = RUN_PROFILE;
            searchPaths.emplace_back(
                GET_FOLDER_DOCUMENT / PROFILE_FILENAME);
            break;
        }
        case LOAD_I18N_DESC: {
            g_fileManagerState = RUN_I18N_DESC;
            searchPaths.emplace_back(
                m_folderStreamI18N / WILDCARD);
            break;
        }
        default:
            unreachable();
        }

        RunSearch(searchPaths);
    }

    // Handles transitions between file loading states
    void TaskFileSearcher::OnStateChange() noexcept
    {
        switch (g_fileManagerState)
        {
        case RUN_BOOT:
            g_fileManagerState = STOP_BOOT;
            break;
        case RUN_BOOT_CUSTOM_AUDIO:
            g_fileManagerState = STOP_BOOT_CUSTOM_AUDIO;
            Audio::g_persistentAudio->SetMuted();
            break;
        case RUN_BOOT_DX:
            g_fileManagerState = STOP_BOOT_DX;
            break;
        case RUN_CUSTOM_SKETCHES:
            g_fileManagerState = STOP_CUSTOM_SKETCHES;
            break;
        case RUN_ALL:
            g_fileManagerState = STOP_ALL;
            break;
        case RUN_I18N_DESC:
            g_fileManagerState = Files::FILE_MAN_STATE_READY;
            break;
        default:
            g_fileManagerState = STOP_PROFILE;
        }
    }

    uint32_t TaskFileSearcher::SetShaderResourceViewsCount()
    {
        // Supported texture extensions
        g_texturesExts = {
            Files::EXT_PNG};
        auto const customArts = FileHandleCount{
            {Files::GetFolderAppDocumentsSettings(L"Sketches")}};
        if (0 < customArts)
            g_texturesExts = {
                Files::EXT_FONT,
                Files::EXT_TEX};
        else
            g_texturesExts = {
                Files::EXT_ART,
                Files::EXT_FONT,
                Files::EXT_TEX};
        return TaskFileSearcherGeneric::SetShaderResourceViewsCount() + customArts;
    }
} // namespace Monad::App