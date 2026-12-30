// ##########################################################################
// ### Copyright © Wlodzimierz O. Kubera. Licensed under the MIT License. ###
// ##########################################################################

// Me
#include "stdafx.h"
#include "FileManager.h"

// STD
#include <ranges>

// Monad
#include "Core/DXSample.h"
#include "Op.h"
#include "System/Exit.h"
#include "Tools/Convert.h"

using namespace std;
namespace fs = filesystem;

namespace Monad
{
    using namespace Exceptions;
    using namespace Files;
    using namespace Kernel;
    using namespace Safety;
    using namespace System;
    using namespace Threads;
    using namespace Tools;

    namespace Files
    {
        Tools::SingleCall g_onceToLoadMP3, g_onceToLoadPNG;
        namespace
        {
            Path FONT_PATH{DummyFolderParameter{}, "Font"};
        }

        VectorPath g_texturesExts;
        SingleCall g_profileOnce;
        atomic_size_t g_fileManagerState = FILE_MAN_STATE_LOAD_BOOT;
        fs::path g_profilePath;
        /// <summary>
        /// Removes the profile file if an exception occurs during processing.
        /// </summary>
        void DropProfile() noexcept
        {
#if defined(MONAD_DROP_FILE)
            if (!g_profilePath.empty())
            {
                std::error_code ec;
                std::filesystem::remove(g_profilePath, ec);
            }
#endif
        }

#pragma region TaskFileHolderGeneric
        TaskFileHolderGeneric::TaskFileHolderGeneric(
            TaskFileSearcherGeneric* const fileSearcher,
            fs::path&& filePath,
            DWORD const fileSize,
            bool const ifDelete) noexcept : ITask{ifDelete},
                                            //c_sequenceNo{ fileSearcher->m_sequenceNo.load() },
                                            m_fileSearcher{fileSearcher},
                                            c_path{move(filePath)},
                                            c_sizeOfBuffer{fileSize}
        {}

        TaskFileHolderGeneric::TaskFileHolderGeneric(
            TaskFileSearcherGeneric* const fileSearcher,
            fs::path&& filePath) noexcept : TaskFileHolderGeneric(fileSearcher,
                                                                  move(filePath),
                                                                  0,
                                                                  false)
        {}
#define WITHOUT_META {m_archiveBuffer.cbegin() + sizeof VectorBytesArchive::FileMeta, m_archiveBuffer.cend()}

        SpanConstBytes const TaskFileHolderGeneric::GetSpan() const noexcept
        {
            if (HasArchive())
                return WITHOUT_META;
            else
                return m_outputBuffer;
        }

        VectorBytes TaskFileHolderGeneric::GetVector()
        {
            if (HasArchive())
                return WITHOUT_META;
            else
                return move(m_outputBuffer);
        }

        wstring TaskFileHolderGeneric::Split::UTF8ToUnicode() const
        {
            return UTF8ToUnicodeView(c_stringView);
        }

        PtrIStream TaskFileHolderGeneric::GetComIStreamTemp() const
        {
            return GetSpan().GetComIStreamTemp();
        }

        PtrIStream TaskFileHolderGeneric::GetComIStreamOnCopy() const
        {
            return GetSpan().GetComIStreamOnCopy();
        }

        void TaskFileHolderGeneric::Run()
        {
#if MONAD_HARDWARE_EXCEPTIONS == 1
            __try
            {
#endif
                OnFile();
#if MONAD_HARDWARE_EXCEPTIONS == 1
            }
            __except (filter(
                GetExceptionCode(),
                GetExceptionInformation()))
            {
                DropProfile();
                Shutdown(EXIT_FAILURE);
            }
#endif
        }
        wstring TaskFileHolderGeneric::GetWFilename() const
        {
            return c_path.stem();
        }

        string TaskFileHolderGeneric::GetFilename() const
        {
            return c_path.stem().string();
        }

        bool TaskFileHolderGeneric::HasArchive() const noexcept
        {
            return !m_archiveBuffer.empty();
        }
#pragma endregion

#pragma region TaskFileHolder
        void TaskFileHolder::OnFile()
        {
            if (!InAnyCloseReason())
                try
                {
                    auto const filename = c_path.filename();
                    auto const ext = filename.extension().wstring();
                    if (auto const extExecIt = m_fileSearcher->c_interpreter.find(ext); m_fileSearcher->c_interpreter.cend() != extExecIt)
                    {
                        {
                            SmartHandleFile const fileReader(
                                c_path,
                                GENERIC_READ,
                                FILE_SHARE_READ,
                                nullptr,
                                OPEN_EXISTING,
                                0);
                            m_archiveBuffer.resize(0 == c_sizeOfBuffer ? fileReader.FileSize() : c_sizeOfBuffer);
                            fileReader.Read(m_archiveBuffer);
                        }
                        if (IsMonadExt(ext))
                        {
                            m_fileSearcher->m_cipher.GetClear(filename, m_archiveBuffer);
                            if (L".monad$art" != ext && m_archiveBuffer.IsCompressed())
                                m_archiveBuffer.DecompressAndClear(m_outputBuffer);
                        }
                        else
                            m_outputBuffer = move(m_archiveBuffer);
                        extExecIt->second(*this);
                    }
                }
                catch (...)
                {
                    DropProfile();
                    throw;
                }
        }
#pragma endregion

#pragma region TaskFileSearcherGeneric
        TaskFileSearcherGeneric::TaskFileSearcherGeneric(
            InitializerListFns interpreter,
            SafetyState& cipher,
            ThreadPool& threadPool) : ITask{false},
                                      c_me{this, g_fileSearcherGeneric},
                                      m_called{true},
                                      c_interpreter{interpreter},
                                      m_cipher{cipher},
                                      m_threadPool{threadPool}
        {}

        TaskFileSearcherGeneric::~TaskFileSearcherGeneric()
        {
            WaitForStateCompletion();
        }

        void TaskFileSearcherGeneric::WaitForStateCompletion() noexcept
        {
            g_fileManagerState = FILE_MAN_STATE_FREE;
            while (1 < GetRefCount())
                SwitchToThread();
        }

        bool TaskFileSearcherGeneric::DecrementIfReferenced() noexcept
        {
            if (0 == InterlockedDecrement64(&m_stateReferenceCount))
                if (InAnyCloseReason())
                    g_fileManagerState = FILE_MAN_STATE_EXCEPTION;
                else
                    return true;
            return false;
        }

        void TaskFileSearcherGeneric::SetCalled() noexcept
        {
            m_called = true;
        }

        void TaskFileSearcherGeneric::RunSearch(
            VectorPath searchPaths)
        {
            m_called = false;

            ThreadPool::ListPtrsTasks listOfPtrsHolders;
            {
                struct FileHandleAssetLoader final : FileHandle
                {
                    FileHandleAssetLoader(
                        VectorPath searchPaths,
                        TaskFileSearcherGeneric* const fileSearcher,
                        ThreadPool::ListPtrsTasks& listOfPointers) : FileHandle{searchPaths},
                                                                     m_fileSearcher{fileSearcher},
                                                                     m_listOfPtrs{listOfPointers}
                    {}
                    void OnFindFile(
                        filesystem::path const& selectedFolder,
                        WIN32_FIND_DATA findFileData) final
                    {
                        fs::path const fileName = ToLower(findFileData.cFileName);
                        wstring const ext = fileName.extension();
                        if (m_fileSearcher->c_interpreter.contains(ext)) [[likely]]
                        {
                            ThreadPool::PtrTask file(new FileRefHolder(
                                m_fileSearcher,
                                selectedFolder / fileName,
                                findFileData.nFileSizeLow));
                            m_listOfPtrs.emplace_front(file);
                            m_fileSearcher->IncrementRefCount();
                        }
                    }

                private:
                    TaskFileSearcherGeneric* const m_fileSearcher;
                    ThreadPool::ListPtrsTasks& m_listOfPtrs;
                } handleLoader{searchPaths, this, listOfPtrsHolders};
                handleLoader.Run();
            }
            if (!listOfPtrsHolders.empty())
                m_threadPool.InsertTasks(listOfPtrsHolders | views::transform(
                                                                 [](auto const& holder) noexcept
                                                                 {
                                                                     return holder.Get();
                                                                 }));
            else
                OnFinishRaw();
        }
        void TaskFileSearcherGeneric::IncrementRefCount() noexcept
        {
            InterlockedIncrement64(&m_stateReferenceCount);
        }

        void TaskFileSearcherGeneric::OnFinish() noexcept
        {
            if (DecrementIfReferenced())
                OnFinishRaw();
        }

        void TaskFileSearcherGeneric::OnFinishRaw() noexcept
        {
            OnStateChange();
            SetCalled();
        }

        fs::path TaskFileSearcherGeneric::GetFontPath(std::string const& fontFace)
        {
            return FONT_PATH / (fontFace + ".monad$fnt"s);
        }

        uint32_t TaskFileSearcherGeneric::SetShaderResourceViewsCount()
        {
            return FileHandleCount{
                {GetFolderRes()}};
        }

        TaskFileSearcherGeneric* g_fileSearcherGeneric = nullptr;
#pragma endregion

#pragma region FileRefHolder
        FileRefHolder::FileRefHolder(
            TaskFileSearcherGeneric* fileSearcher,
            fs::path&& filePath,
            DWORD const fileSize) noexcept : TaskFileHolder{
                                                 fileSearcher,
                                                 move(filePath),
                                                 fileSize,
                                                 true}
        {}

        FileRefHolder::~FileRefHolder()
        {
            m_fileSearcher->OnFinish();
        }
#pragma endregion

#pragma region FileHandleCount
        FileHandleCount::FileHandleCount(
            Kernel::VectorPath const& searchFolders) : FileHandle(ranges::to<Kernel::VectorPath>(std::views::transform(searchFolders,
                                                                                                                       [](auto const& newPath)
                                                                                                                       { return newPath / WILDCARD_ANY; }))),
                                                       m_count()
        {
            Run();
        }

        FileHandleCount::FileHandleCount(
            Files::DummyFolderParameter,
            Kernel::VectorPath const& searchFolders) : FileHandle(searchFolders),
                                                       m_count()
        {
            Run();
        }

        void FileHandleCount::OnFindFile(
            fs::path const&,
            WIN32_FIND_DATA findFileData)
        {
            if (ranges::find(
                    g_texturesExts,
                    fs::path(ToLower(findFileData.cFileName)).extension()) != g_texturesExts.cend())
                ++m_count;
        }

        void FileHandleCount::OnFindDirectory(
            fs::path const& selectedFolder,
            WIN32_FIND_DATA findFileData)
        {
            m_count += FileHandleCount{
                Files::DummyFolderParameter{},
                {selectedFolder / findFileData.cFileName / WILDCARD_ANY}};
        }

        FileHandleCount::operator uint32_t() const
        {
            THROW_EXC_IFFALSE(Exceptions::OutOfRange, m_count < 32768, L"Cannot count more files");
            return m_count;
        }
#pragma endregion
    } // namespace Files
} // namespace Monad
