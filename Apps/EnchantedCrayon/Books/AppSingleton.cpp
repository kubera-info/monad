// ##########################################################################
// ### Copyright © Wlodzimierz O. Kubera. Licensed under the MIT License. ###
// ##########################################################################

// Me
#include "stdafx.h"
#include "AppSingleton.h"

// Monad
#include "Globals/__MonadGlobals.h"
#include "Core/DXSample.h"
#include "Exceptions/Exceptions.h"
#include "GUI/Frame.h"
#include "Win32Application.h"
#include "Files/Registry.h"
#include "Files/FileManager.h"
#include "Fonts/__MonadFont.h"
#include "Input/Cursor.h"
#include "Renderer/States.h"
#include "System/Exit.h"
#include "Threads/__MonadThread.h"
#include "System/Parameter.h"
#include "Tools/Convert.h"
#include "System/ResourceLoader.h"
#include "System/System.h"

using namespace std;
namespace fs = filesystem;

namespace Monad
{
    using namespace Files;
    using namespace Fonts;
    using namespace I18N;
    using namespace Exceptions;
    using namespace Input;
    using namespace Kernel;
    using namespace Renderer;
    using namespace Renderer::InputLayout;
    using namespace Threads;
    using namespace Wnd;

    namespace App
    {
        PersistentSingleton::Config::ConfigRecordGlobal g_applied;
        namespace
        {
            inline RENDERER_QUALITIES GetValidatedQuality(
                uint32_t const qualityFromReg) noexcept
            {
                return RENDERER_QUALITY_HI >= qualityFromReg ? static_cast<RENDERER_QUALITIES>(qualityFromReg) : RENDERER_QUALITY_MED;
            }
        } // namespace

#pragma region PersistentSingleton
        PersistentSingleton::PersistentSingleton() : c_me{
                                                         this,
                                                         g_singleton},
                                                     m_audioManager{g_applied.m_audio, {Audio::STREAM, Audio::JINGLE, Audio::DESCRIBE}},
                                                     m_threadPool{
                                                         THREAD_NAME_GLOBAL_POOL,
#if defined _DEBUG
                                                         1},
#else
                                                         GetOptimalMapSize({{16U, 8U},
                                                                            {12U, 6U},
                                                                            {8U, 5U},
                                                                            {6U, 4U}},
                                                                           thread::hardware_concurrency(),
                                                                           2U)},
#endif
                                                     m_satellitesManager{m_2D}
        {
            m_cursorControl.SetNewCurrentCursor(CURSOR_WAIT);
            InsertTaskSearcher2(FILE_MAN_STATE_LOAD_BOOT);
        }

        void PersistentSingleton::OnCreateDevice()
        {
            m_d3dSingleton = make_unique<CombineD3DSingleton>();
        }

        void PersistentSingleton::CreateFull()
        {
            m_d3dSingleton->CreateFull();
        }

        void PersistentSingleton::OnDestroyDevice() noexcept
        {
            m_fileSearcher.WaitForStateCompletion();
            Pages::g_hourGlassBlockingRefs.Wait();
            m_repository.OnClearD3DAssets();

            Pages::SetMyCursor();
            m_cursorControl.SetNewCurrentCursor(CURSOR_WAIT);
            m_d3dSingleton.reset();

            g_fileManagerState = STOP_BOOT_CUSTOM_AUDIO;
            Pages::g_processingPages = false;
        }

        void PersistentSingleton::InsertTask(
            Threads::ThreadPool::ITask* const task)
        {
            m_threadPool.InsertTask(task);
        }

        void PersistentSingleton::InsertTaskSearcher2(
            size_t const newState)
        {
            g_fileManagerState = newState;
            InsertTask(
                &m_fileSearcher);
        }

        void PersistentSingleton::InsertTaskProfile()
        {
            InsertTask(&m_taskSaverProfileIco);
        }

        void PersistentSingleton::ArrangeSatellites()
        {
            m_satellitesManager.ArrangeSatellites();
        }

        bool PersistentSingleton::IsFull() const noexcept
        {
            return m_d3dSingleton->m_world && m_d3dSingleton->m_world->m_full;
        }

        void PersistentSingleton::SetPalette() noexcept
        {
            m_repository.m_currentArtProfile.m_currentArt->second.m_palette = m_d3dSingleton->m_world->m_full->SetPalette();
        }

        /*void PersistentSingleton::DeepResetDevice()
		{

			if (static Tools::SingleCall onceResetApp; onceResetApp.test_and_set()) // Do not repeat if already running
				return;
			System::Shutdown();
			STARTUPINFO si{ .cb = sizeof STARTUPINFO };
			PROCESS_INFORMATION pi{};

			auto page = Pages::g_currentPage;
			if (L"unknown" == page || L"boot" == page)
				page.clear();
			else if (L"printing" == page)
				page = L"game";
			// Start the child process.
			ExecuteApp(
				Files::GetModulePath(),
				{
					{ System::g_pageNo, page },
					{ System::g_wallpaper, m_fileSearcher.FOLDER_BOOT2_WALLPAPER } });
		}*/

        void PersistentSingleton::ResetDevice()
        {
            OnDestroyDevice();
            OnCreateDevice();
        }

        namespace
        {
            struct TaskResetDevice final : Threads::ThreadManager::ITask
            {
                TaskResetDevice() noexcept : ITask(false)
                {}
                void Run()
                {
                    g_singleton->ResetDevice();
                }
            } g_resetDevice;
        } // namespace

        void PersistentSingleton::EnqueueResetDevice()
        {
            m_threadWndMessage.InsertTask(&g_resetDevice);
        }

        void PersistentSingleton::SaveOnDestroy() noexcept
        {
            if (m_d3dSingleton && IsWM_CLOSE() && IsFull())
                SetPalette();
        }

        CombineCursorCrayon& PersistentSingleton::GetArrowCursor() noexcept
        {
            return m_d3dSingleton->m_world->m_full->m_arrowCursor;
        }

        namespace
        {
            struct ITaskReorganize final : ThreadManager::ITask
            {
                ITaskReorganize() noexcept : ITask{false}
                {}
                void Run()
                {
                    g_singleton->ArrangeSatellites();
                }
            } g_reorganize;
        } // namespace
        void PersistentSingleton::EnqueueReorganize()
        {
            m_threadWndMessage.InsertTask(&g_reorganize);
        }
        PersistentSingleton* g_singleton(nullptr);
#pragma endregion

#pragma region PersistentSingleton::CombineD3DSingleton
        PersistentSingleton::CombineD3DSingleton::CombineD3DSingleton()
        {
            g_singleton->m_fileSearcher.SetPaths();
            g_samplers.SetAnisotropy(g_applied.m_quality + 1);
            g_singleton->m_monitorConf = {};
            auto const
                width = g_singleton->m_monitorConf.GetWidth(),
                height = g_singleton->m_monitorConf.GetHeight();
            DXSample::UpdateForSizeChange(
                width,
                height);
            MoveWindow(
                Globals::g_mainWindow,
                0,
                0,
                width,
                height,
                FALSE);
            OnAspectRatio();
        }

        void PersistentSingleton::CombineD3DSingleton::Initialize()
        {
            m_world = make_unique<CombineWorld>();
            AddRenderedObject(m_world.get());
            FireEventFont();
        }

        void PersistentSingleton::CombineD3DSingleton::CreateFull()
        {
            m_world->CreateFull();
            FireEventFont();
        }
#pragma endregion

#pragma region PersistentSingleton::Config
        PersistentSingleton::Config::Config()
        {
            struct RegistryReadProfile : Registry
            {
                RegistryReadProfile(ConfigRecord& profile) : Registry{KEY_READ, Globals::g_userProfile}
                {
                    profile = {
                        .m_audio = GetBool(
                            L"Audio",
                            true),
                        .m_printer = GetBool(
                            L"Printer",
                            true),
                        .m_exit = GetBool(
                            L"Exit",
                            true),
                        .m_vSync = GetBool(
                            L"VSync",
                            false),
                        .m_quality = GetValidatedQuality(
                            GetDWORD(
                                L"Quality",
                                RENDERER_QUALITY_MED))};

                    if (auto const locale =
                            GetString(
                                L"Locale");
                        !locale.empty())
                    {
                        profile.m_locale = locale;
                        g_defaultLocaleManager.SetLocaleName(
                            profile.m_locale);
                        g_singleton->InsertTaskProfile();
                    }
                }
            } readProfile(m_before);
            RollbackChanges();
        }

        void PersistentSingleton::Config::ApplyChanges()
        {
            struct RegistryWriteProfile : Registry
            {
                inline RegistryWriteProfile() noexcept : Registry{KEY_WRITE, Globals::g_userProfile}
                {
                    SetBool(
                        L"Audio",
                        g_applied.m_audio);
                    SetBool(
                        L"Printer",
                        g_applied.m_printer);
                    SetBool(
                        L"Exit",
                        g_applied.m_exit);
                    SetBool(
                        L"VSync",
                        g_applied.m_vSync);
                    SetDWORD(
                        L"Quality",
                        g_applied.m_quality);
                    SetString(
                        L"Locale",
                        g_applied.m_locale);
                }
            } writeProfile;
            Pages::g_aAChanged = m_before.m_quality != g_applied.m_quality;
            bool const lang = m_before.m_locale != g_applied.m_locale;
            Pages::g_langChanged2 = lang && m_before.m_quality != g_applied.m_quality;
            Pages::g_langChanged = lang && m_before.m_quality == g_applied.m_quality;
            bool const audioChanged = m_before.m_audio != g_applied.m_audio;
            m_before = g_applied;
            if (audioChanged)
            {
                Audio::g_persistentAudio->SetMuted();
                return;
            }
            if (lang)
            {
                g_defaultLocaleManager.SetLocaleName(
                    g_applied.m_locale);
                Win32ApplicationGeneric::SetTitle();
                g_singleton->m_satellitesManager.SetTitle();
                g_singleton->InsertTaskProfile();
            }
            if (Pages::g_langChanged && !Pages::g_aAChanged)
            {
                g_singleton->m_fileSearcher.SetPaths();
                g_singleton->InsertTaskSearcher2(LOAD_I18N_DESC);
            }
            ApplyVSync();
            if (Pages::g_aAChanged)
                g_singleton->ResetDevice();
            else
                Pages::SelectPage("main_menu"_pageNo);
        }

        void PersistentSingleton::Config::ApplyVSync() noexcept
        {
            m_vSync = g_applied.m_vSync;
        }

        void PersistentSingleton::Config::RollbackChanges() noexcept
        {
            static_cast<ConfigRecord&>(g_applied) = m_before;
        }

        bool PersistentSingleton::Config::IsChanged() const noexcept
        {
            return g_applied.m_audio != m_before.m_audio || g_applied.m_printer != m_before.m_printer || g_applied.m_exit != m_before.m_exit || g_applied.m_vSync != m_before.m_vSync || g_applied.m_quality != m_before.m_quality || g_applied.m_locale != m_before.m_locale;
        }

        namespace
        {
            wstring const g_med = L"Med"s, g_hi = L"Hi"s, g_lo = L"Lo"s;
        }

        wstring const& PersistentSingleton::Config::ConfigRecord::GetStringRendererQuality() const noexcept
        {
            switch (m_quality)
            {
            case RENDERER_QUALITY_MED:
                return g_med;
            case RENDERER_QUALITY_HI:
                return g_hi;
            default:
                return g_lo;
            }
        }
        PersistentSingleton::Config::ConfigRecordGlobal::ConfigRecordGlobal()
        {
            g_defaultLocaleManager.SetLocaleName(m_locale);
        }
#pragma endregion
    } // namespace App
} // namespace Monad