// ##########################################################################
// ### Copyright © Wlodzimierz O. Kubera. Licensed under the MIT License. ###
// ##########################################################################

// Me
#include "stdafx.h"
#include "System/ResourceLoader.h"

// Monad
#include "Exceptions/Exceptions.h"
#include "Files/Op.h"
#include "Files/SaveUTF8.h"
#include "Files/Folder.h"
#include "Globals/__MonadGlobals.h"
#include "resource.h"
#include "GUI/__MonadGUI.h"
#include <limits>

using namespace std::string_literals;
namespace fs = std::filesystem;

namespace Monad::System
{
    namespace
    {
        inline DWORD GetFileAttributesWInternal(fs::path const& name)
        {
            auto const attributes = GetFileAttributesW(name.c_str());
            if (attributes == INVALID_FILE_ATTRIBUTES)
                OutputDebugStringW((L"Profile's fs object's error while writting attributes for: " + name.wstring()).c_str());
            return attributes;
        }

        /* BOOL */ void SetFileAttributesWInternal(
            fs::path const& name,
            DWORD attributes = 0)
        {
            if (SetFileAttributesW(
                    name.c_str(),
                    attributes) == FALSE)
            {
                OutputDebugStringW((L"Profile's fs object's error while reading attributes for: " + name.wstring()).c_str());
                //return FALSE;
            }
            //return TRUE;
        }

#pragma pack(push, 1)
        // ICO file format structures
        struct ICONDIRENTRY
        {
            BYTE bWidth, bHeight, bColorCount, bReserved;
            WORD wPlanes, wBitCount;
            DWORD dwBytesInRes, dwImageOffset; // offset from start of file (differs from GRPICONDIRENTRY which has WORD nId)
        };

        struct ICONDIR
        {
            WORD idReserved, idType /* 1 = icon */, idCount;
            ICONDIRENTRY idEntries[1];
        };

        // PE resource group icon structures
        struct GRPICONDIRENTRY
        {
            BYTE bWidth, bHeight, bColorCount, bReserved;
            WORD wPlanes, wBitCount;
            DWORD dwBytesInRes;
            WORD nId; // RT_ICON resource ID
        };

        struct GRPICONDIR
        {
            WORD idReserved, idType, idCount;
            GRPICONDIRENTRY idEntries[1];
        };
#pragma pack(pop)

        void ExtractIconToFile(int groupIconId, fs::path const& outIcoPath)
        {
            // Load the RT_GROUP_ICON resource
            HRSRC hGrpRes = FindResourceW(g_hInstance, MAKEINTRESOURCE(groupIconId), RT_GROUP_ICON);
            THROW_EXC_IFNULL(Exceptions::InvalidCall, hGrpRes, L"RT_GROUP_ICON not found");

            DWORD const groupSize = SizeofResource(g_hInstance, hGrpRes);
            constexpr size_t groupHeaderSize = sizeof(WORD) * 3;
            if (groupSize < groupHeaderSize)
                THROW_EXC(Exceptions::InvalidCall, HRESULT_FROM_WIN32(ERROR_INVALID_DATA), L"RT_GROUP_ICON header is truncated");

            HGLOBAL hGrpData = LoadResource(g_hInstance, hGrpRes);
            THROW_EXC_IFNULL(Exceptions::InvalidCall, hGrpData, L"RT_GROUP_ICON resource data not loaded");

            LPVOID pGrpData = LockResource(hGrpData);
            THROW_EXC_IFNULL(Exceptions::InvalidCall, pGrpData, L"RT_GROUP_ICON resource not locked");

            GRPICONDIR* pGrp = reinterpret_cast<GRPICONDIR*>(pGrpData);
            WORD const count = pGrp->idCount;
            if (pGrp->idReserved != 0 || pGrp->idType != 1 || count == 0)
                THROW_EXC(Exceptions::InvalidCall, HRESULT_FROM_WIN32(ERROR_INVALID_DATA), L"RT_GROUP_ICON header is invalid");

            size_t const entriesSize = static_cast<size_t>(count) * sizeof(GRPICONDIRENTRY);
            if (groupSize < groupHeaderSize + entriesSize)
                THROW_EXC(Exceptions::InvalidCall, HRESULT_FROM_WIN32(ERROR_INVALID_DATA), L"RT_GROUP_ICON entries are truncated");

            // Collect raw data for each RT_ICON entry
            struct IconImage
            {
                GRPICONDIRENTRY entry;
                std::vector<BYTE> data;
            };
            std::vector<IconImage> images(count);

            for (WORD i = 0; i < count; i++)
            {
                images[i].entry = pGrp->idEntries[i];

                HRSRC hIconRes = FindResourceW(g_hInstance, MAKEINTRESOURCE(images[i].entry.nId), RT_ICON);
                THROW_EXC_IFNULL(Exceptions::InvalidCall, hIconRes, L"RT_ICON not found");

                DWORD const size = SizeofResource(g_hInstance, hIconRes);
                if (size == 0 || size != images[i].entry.dwBytesInRes)
                    THROW_EXC(Exceptions::InvalidCall, HRESULT_FROM_WIN32(ERROR_INVALID_DATA), L"RT_ICON size is invalid");

                HGLOBAL hIconData = LoadResource(g_hInstance, hIconRes);
                THROW_EXC_IFNULL(Exceptions::InvalidCall, hIconData, L"RT_ICON resource data not loaded");

                LPVOID pData = LockResource(hIconData);
                THROW_EXC_IFNULL(Exceptions::InvalidCall, pData, L"RT_ICON resource not locked");

                BYTE* pImage = reinterpret_cast<BYTE*>(pData);
                images[i].data.assign(pImage, pImage + size);
            }

            // Build the .ico file in memory
            // Header + entries + image data
            size_t const headerSize = sizeof(WORD) * 3 + sizeof(ICONDIRENTRY) * count;
            size_t offset = headerSize;
            constexpr size_t maxDword = std::numeric_limits<DWORD>::max();
            if (offset > maxDword)
                THROW_EXC(Exceptions::OutOfRange, HRESULT_FROM_WIN32(ERROR_FILE_TOO_LARGE), L"ICO header is too large");

            for (auto const& image : images)
            {
                if (image.data.size() > maxDword || offset > maxDword ||
                    image.data.size() > std::numeric_limits<size_t>::max() - offset)
                    THROW_EXC(Exceptions::OutOfRange, HRESULT_FROM_WIN32(ERROR_FILE_TOO_LARGE), L"ICO image exceeds format limits");
                offset += image.data.size();
            }

            Files::SmartHandleFile fileToWrite{
                outIcoPath,
                GENERIC_WRITE,
                0,
                NULL,
                CREATE_ALWAYS,
                0};

            // Write ICONDIR header
            constexpr WORD const reserved = 0, type = 1;
            fileToWrite.WriteType(reserved);
            fileToWrite.WriteType(type);
            fileToWrite.WriteType(count);

            // Write ICONDIRENTRY array (with file offsets)
            offset = headerSize;
            for (auto const& image : images)
            {
                const ICONDIRENTRY entry{
                    .bWidth = image.entry.bWidth,
                    .bHeight = image.entry.bHeight,
                    .bColorCount = image.entry.bColorCount,
                    .bReserved = 0,
                    .wPlanes = image.entry.wPlanes,
                    .wBitCount = image.entry.wBitCount,
                    .dwBytesInRes = static_cast<DWORD>(image.data.size()),
                    .dwImageOffset = static_cast<DWORD>(offset)};
                fileToWrite.WriteType(entry);
                offset += image.data.size();
            }

            // Write raw image data
            for (auto const& image : images)
                fileToWrite.Write(image.data);
        }
    } // namespace
    TaskSaverProfileIco::TaskSaverProfileIco() : Threads::ThreadPool::ITask(false)
    {}

    void TaskSaverProfileIco::Run()
    {
        auto const profile{
            L"\uFEFF[.ShellClassInfo]\nIconResource=logo.ico,0\nLocalizedResourceName="s + GUI::RemoveEmojiIcon(Globals::g_shortAppName.GetVal())};
        auto const
            profileFolder = Files::GetFolderAppDocumentsSettingsGeneric(Globals::g_userFolder),
            desktopIniPath = profileFolder / "desktop.ini",
            desktopIcoPath = profileFolder / "logo.ico";
        SetFileAttributesWInternal(
            profileFolder);
        SetFileAttributesWInternal(
            desktopIcoPath);
        SetFileAttributesWInternal(
            desktopIniPath);
        ExtractIconToFile(
            IDI_MAIN_ICON,
            desktopIcoPath);
        Files::SaveStringAs(
            desktopIniPath,
            profile);
        SetFileAttributesWInternal(
            desktopIcoPath,
            FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM);
        SetFileAttributesWInternal(
            desktopIniPath,
            FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM);
        SetFileAttributesWInternal(
            profileFolder,
            GetFileAttributesWInternal(profileFolder) | FILE_ATTRIBUTE_SYSTEM);
        SHChangeNotify(
            SHCNE_UPDATEITEM,
            SHCNF_PATHW | SHCNF_FLUSH,
            profileFolder.c_str(),
            NULL);
        SHChangeNotify(
            SHCNE_UPDATEITEM | SHCNE_ATTRIBUTES,
            SHCNF_PATHW | SHCNF_FLUSH,
            profileFolder.c_str(),
            NULL);
        DWORD_PTR result;
        SendMessageTimeout(HWND_BROADCAST,
                           WM_SETTINGCHANGE,
                           0,
                           (LPARAM)L"Policy",
                           SMTO_ABORTIFHUNG | SMTO_NORMAL,
                           3000,
                           &result);
    }
    TaskSaverProfileIco g_SetProfileFolder;
} // namespace Monad::System
