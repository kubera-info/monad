// ##########################################################################
// ### Copyright © Wlodzimierz O. Kubera. Licensed under the MIT License. ###
// ##########################################################################

// Me
#include "stdafx.h"
#include "Folder.h"

// Platform
#pragma comment(lib, "OneCore.Lib")

// STD
#include <limits>
#include <memory>

// Monad
#include "__MonadFile.h"
#include "Globals/__MonadGlobals.h"

using namespace std;
namespace fs = std::filesystem;
using namespace std::string_literals;

namespace Monad::Files
{
    fs::path GetFolderGeneric(
        GUID const rfid)
    {
        struct Mem
        {
            Mem() noexcept = default;
            ~Mem()
            {
                // nullptr is OK for this subprogram
                CoTaskMemFree(m_str);
            }
            Mem(Mem const&) = delete;
            Mem& operator=(Mem const&) = delete;
            Mem(Mem&&) = delete;
            Mem& operator=(Mem&&) = delete;

            wchar_t* m_str = nullptr;
        } folder;
        if (FAILED(SHGetKnownFolderPath(
                rfid,
                KF_FLAG_DEFAULT,
                nullptr,
                &folder.m_str)))
            throw runtime_error("Get Known Folder Path");
        return folder.m_str;
    }

    fs::path GetFolderSystem()
    {
        return GetFolderGeneric(FOLDERID_System);
    }

    fs::path GetModulePathInternal()
    {
        unique_ptr<wchar_t[]> pathModule =
            make_unique_for_overwrite<wchar_t[]>(
                UNICODE_STRING_MAX_CHARS);
        if (FAILED(GetModuleFileName(
                nullptr,
                pathModule.get(),
                UNICODE_STRING_MAX_CHARS)))
            throw runtime_error("FS Path");
        return pathModule.get();
    }

    fs::path GetModulePath()
    {
        static fs::path pathModule = GetModulePathInternal();
        return pathModule;
    }

    fs::path GetFolderAppDocumentsSettingsGeneric(
        fs::path const& profileName)
    {
        if (!profileName.empty())
        {
            fs::path profileFolder = GetFolderGeneric(FOLDERID_Documents) / profileName;
            fs::create_directories(profileFolder);
            return profileFolder;
        }
        else
            return L"";
    }

    fs::path GetFolderAppDocumentsSettings(
        fs::path const& folderVersion)
    {
        if (!Globals::g_userFolder.empty())
        {
            fs::path profileFolder = GetFolderAppDocumentsSettingsGeneric(Globals::g_userFolder) / folderVersion;
            fs::create_directories(profileFolder);
            return profileFolder;
        }
        else
            return L"";
    }

    fs::path GetFolderRes()
    {
        return GetFolderBin().parent_path() / L"Res"s;
    }

    Path::Path(
        DummyFolderParameter,
        path const& source) : path{Files::GetFolderRes() / source}
    {}

    Path& Path::operator=(
        path const& source)
    {
        path::operator=(source);
        return *this;
    }

    Path& Path::operator=(
        path&& source) noexcept
    {
        path::operator=(move(source));
        return *this;
    }

    fs::path GetFolderBin()
    {
        return GetModulePath().parent_path();
    }

    /*void RemoveFolderWithDescendants(const fs::path& path)
	{
		if (fs::exists(path) && fs::is_directory(path))
		{
			for (const auto& entry : fs::directory_iterator(path))
				fs::remove_all(entry.path());
			fs::remove(path);
		}
	}*/
} // namespace Monad::Files