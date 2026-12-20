// ##########################################################################
// ### Copyright © Wlodzimierz O. Kubera. Licensed under the MIT License. ###
// ##########################################################################

// Me
#include "stdafx.h"
#include "Exceptions.h"

// Platform
#if defined _DEBUG
    #pragma comment(lib, "comsuppwd.lib")
#else
    #pragma comment(lib, "comsuppw.lib")
#endif
#include <comdef.h>

// STD
#include <atomic>
#include <mutex>
#include <xcall_once.h>

// Monad
#include "Trace.h"
#include "System/__MonadSystem.h"
#include "System/Console.h"
#include "Globals/__MonadGlobals.h"
#include "GUI/__MonadGUI.h"
#include "Files/Temporary.h"
#include "Files/XML.h"
#include "Files/SaveUTF8.h"
#include "Pages/__MonadPage.h"
#include "System/Execute.h"
#include "System/System.h"
#include "System/Exit.h"
#include "System/Library.h"
#include "System/Parameter.h"
#include "Tools/Convert.h"
#include "Files/Folder.h"

using namespace std;
namespace fs = std::filesystem;

#if MONAD_HARDWARE_EXCEPTIONS == 1
    #pragma message("Supported hardware exceptions.")
#endif

namespace Monad
{
    using namespace Files;
    using namespace Globals;
    using namespace System;
    using namespace Tools;

    namespace Exceptions
    {
        //BOOL g_reboot = FALSE;
        namespace
        {
            enum CLOSE_REASON_STATES : size_t
            {
                CLOSE_REASON_STATE_OK,
                CLOSE_REASON_STATE_WM_CLOSE_CALLED,
                CLOSE_REASON_STATE_CPP_EXCEPTION,
                CLOSE_REASON_STATE_HARDWARE_EXCEPTION
            };
            volatile CLOSE_REASON_STATES g_closeReason = CLOSE_REASON_STATE_OK;

            bool SetReason(
                CLOSE_REASON_STATES closeReason) noexcept
            {
                bool result = false;
                static once_flag C;
                call_once(C, [&] noexcept
                          {
						result = true;
						g_closeReason = closeReason; });
                return result;
            }

            [[noreturn]]
            inline void Fatal() noexcept
            {
#if defined _DEBUG
                OutputDebugStringW(L"Fatal, stack of exceptions\n");
#else
                ExitProcess(EXIT_FAILURE);
#endif
            }

            void MsgBox(
                [[maybe_unused]] wstring const& exceptionClass,
                [[maybe_unused]] wstring const& report,
                [[maybe_unused]] HRESULT const hr,
                [[maybe_unused]] wstring const& stage,
                [[maybe_unused]] CLOSE_REASON_STATES const closeReason)
            {
                if (!SetReason(closeReason))
                    return;
                OutputDebugStringW(L"---\nException has been created\n");
                OutputDebugStringW(stage.c_str());
                OutputDebugStringW(StringFromAnyULongHex(hr).c_str());
                OutputDebugStringW(_com_error(hr).ErrorMessage());
                wstring const horizontal(L"\n\t--------------------\n\t");
                wstring const errStr = L"\nError: " + I18N::g_defaultLocaleManager.GetLocaleName() + horizontal + report + L".\n" + horizontal + L"\tClass: " + exceptionClass + horizontal + L"Operation: " + stage + horizontal + L"Code: " + StringFromAnyULongHex(hr) + horizontal + L"Message: " + _com_error(hr).ErrorMessage() + L"\n";
                OutputDebugStringW(errStr.c_str());

                switch (Globals::g_exceptionReportingMethod)
                {
                    using enum EXCEPTION_PRESENTATION;
                case REPORT_EXE: {
                    {
                        /// <summary>
                        /// Low quality as a safe mode settings
                        /// </summary>
                        /*struct RegistryWriteSafeMode : Registry
						{
							inline RegistryWriteSafeMode() noexcept :
								Registry{ KEY_WRITE }
							{
								SetDWORD(L"Quality", 0ul);
							}
						} safeModeRegistry;*/
                    }

                    wstring errorType;
                    if (CLOSE_REASON_STATE_HARDWARE_EXCEPTION == closeReason)
                        errorType = PAR_VAL_HARDWARE;
                    else if (exceptionClass.ends_with(L"CapsFailed"s))
                        errorType = PAR_VAL_INFO;
                    else
                        errorType = PAR_VAL_REPORT;
                    //const HRESULT hr = DXGI_ERROR_DEVICE_REMOVED == hr ? g_d3d12Core->m_device->GetDeviceRemovedReason() : hr;

                    fs::path const pathToReportXML = fs::temp_directory_path() / (Files::GlobalFileNameSuffix().wstring() + L".$$$"s);

                    {
                        auto const xmlFileImage = XMLManager{{{PAR_NAME_CLASS, exceptionClass},
                                                              {PAR_NAME_EXCEPTION, report},
                                                              {PAR_NAME_HRESULT, StringFromAnyULongHex(hr)},
                                                              {PAR_NAME_STAGE, stage},
                                                              {PAR_NAME_PAGE, UTF8ToUnicode(Pages::g_currentPage)},
                                                              {PAR_NAME_TYPE, errorType},
                                                              {PAR_NAME_THREAD_NAME, Threads::GetThreadName()},
                                                              {PAR_NAME_I18N, I18N::g_defaultLocaleManager.GetLocaleName()},
                                                              {PAR_NAME_GPU, g_adapterDesc},
                                                              {PAR_NAME_APP_TITLE, GUI::RemoveEmojiIcon(g_fullAppName)},
                                                              {PAR_NAME_SALT, UTF8ToUnicode(g_sha256Salt)},
                                                              {PAR_NAME_SHORT_NAME, GUI::RemoveEmojiIcon(Globals::g_shortAppName)},
                                                              {PAR_NAME_PATH, GetModulePath()},
                                                              {PAR_NAME_WHO_AM_I, g_whoAmI},
                                                              {PAR_NAME_VERSION, GetAppVersionAndArch()},
                                                              {PAR_NAME_NATIVE, IsOSWine() ? L"WineHQ"s : L"Native Windows"s},
                                                              {PAR_NAME_ICO, to_wstring(g_sourceIcon)}},
                                                             XML_NO_ELEMENTS}
                                                      .BuildXML();
                        SmartHandle fileHandle = SaveStringAsWithDACL(
                            pathToReportXML,
                            xmlFileImage);

                        System::SmartHandle event(CreateEvent(NULL, TRUE, FALSE, g_childEvent));

                        OutputDebugStringA(("\n" + xmlFileImage + "\n").c_str());
                        ExecuteApp(
                            GetFolderBin() / L"Report.exe"sv,
                            {{FILENAME_REPORT,
                              to_wstring(reinterpret_cast<unsigned long long>(fileHandle.operator HANDLE const()))}});
                        /*DWORD result = */ WaitForSingleObject(event, 4000);
                    }
                }
                break;
                case REPORT_TO_CONSOLE: {
                    OutputDebugStringW(L"No GUI");
                }
                break;
                case MESSAGE_BOX: {
                    wstring const errStrMsg =
                        report + L".\n" + horizontal + L"Class: " + exceptionClass + horizontal + L"Operation: " + stage + horizontal + L"Message: " + _com_error(hr).ErrorMessage();
                    MessageBox(0, errStrMsg.c_str(), Globals::g_fullAppName.GetVal().c_str(), MB_ICONERROR | MB_TASKMODAL | MB_ICONERROR);
                }
                break;
                default:
                    unreachable();
                }
                Shutdown(EXIT_FAILURE);
            }
        } // namespace

        int32_t filter(
            [[maybe_unused]] uint32_t code,
            [[maybe_unused]] struct _EXCEPTION_POINTERS* exceptionPointers) noexcept
        {
#if MONAD_HARDWARE_EXCEPTIONS == 1
            HRESULT hr = NtStatusToHresult(code);
            MsgBox(PAR_VAL_HARDWARE,
                   I18N::Errors::HARDWARE_EXCEPTION.GetVal(),
                   hr,
                   StringFromAnyULongHex(exceptionPointers->ExceptionRecord->ExceptionAddress),
                   CLOSE_REASON_STATE_HARDWARE_EXCEPTION);
            Fatal();
#else
            return EXCEPTION_CONTINUE_SEARCH;
#endif
        }

        HRESULT NtStatusToHresult(
            NTSTATUS status) noexcept
        {
            struct SystemLibraryNtdll : private SystemLibrary
            {
                SystemLibraryNtdll() : SystemLibrary{g_Ntdll, false}
                {}

                using LPRtlNtStatusToDosError = DWORD(WINAPI*)(NTSTATUS);
                LPRtlNtStatusToDosError const c_fnRtlNtStatusToDosError = reinterpret_cast<LPRtlNtStatusToDosError>(GetProcAddress("RtlNtStatusToDosError"));
            };
            return HRESULT_FROM_WIN32(SystemLibraryNtdll{}.c_fnRtlNtStatusToDosError(status));
        }

        bool IsValid() noexcept
        {
            return g_closeReason < CLOSE_REASON_STATE_CPP_EXCEPTION;
        }

        bool IsWM_CLOSE() noexcept
        {
            return CLOSE_REASON_STATE_WM_CLOSE_CALLED == g_closeReason;
        }

        bool InAnyCloseReason() noexcept
        {
            return CLOSE_REASON_STATE_OK != g_closeReason;
        }

        void RegisterWM_CLOSE() noexcept
        {
            SetReason(CLOSE_REASON_STATE_WM_CLOSE_CALLED);
        }

        [[noreturn]]
        void ReportAndTerminate() noexcept
        {
            MsgBox(
                L"terminate",
                I18N::Errors::EXCEPTION_TITLE.GetVal(),
                E_FAIL,
                L"Terminate",
                CLOSE_REASON_STATE_CPP_EXCEPTION);
            Fatal();
        }

        ExceptionGeneric::ExceptionGeneric(
            HRESULT const hr,
            wstring const& stage,
            wstring const& message,
            string const& exceptionClass) noexcept
        {
            MndOutputDebugString(L"---\n");
            MsgBox(
                UTF8ToUnicode(exceptionClass),
                message,
                hr,
                stage,
                CLOSE_REASON_STATE_CPP_EXCEPTION);
        }

        ExceptionGeneric::ExceptionGeneric(
            exception const& stdException) : ExceptionGeneric{
                                                 E_FAIL,
                                                 L"Std Exception",
                                                 UTF8ToUnicode(stdException.what()),
                                                 typeid(stdException).name()}
        {}
    } // namespace Exceptions
} // namespace Monad