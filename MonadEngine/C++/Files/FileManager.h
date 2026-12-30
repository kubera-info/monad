// ##########################################################################
// ### Copyright © Wlodzimierz O. Kubera. Licensed under the MIT License. ###
// ##########################################################################

#pragma once

// Monad
#include "Audio/__MonadAudio.h"
#include "Kernel/Templates.h"
#include "Struct.h"
#include "Handle.h"
#include "Folder.h"
#include "Threads/ThreadPool.h"
#include "Tools/SingleCall.h"
#include "Repository/Repo.h"
#include "Fonts/FontLoader.h"
#include "Audio/Persistent.h"

namespace Monad::Files
{
    extern Tools::SingleCall g_onceToLoadMP3, g_onceToLoadPNG;
        
    /// <summary>
    /// File extensions used by the engine.
    /// These represent encrypted or packed texture formats.
    /// </summary>
    inline constexpr wchar_t const
        *EXT_ART = L".monad$art",
        *EXT_FONT = L".monad$fnt",
        *EXT_TEX = L".monad$tex",
        *EXT_DDS = L".dds",
        *EXT_JPG = L".jpg",
        *EXT_PNG = L".png";

    extern Kernel::VectorPath g_texturesExts;

    struct FileRefHolder;
    struct TaskFileHolder;
    struct TaskFileHolderGeneric;

    /// <summary>
    /// Profile data is loaded a single time by the File Manager for each execution of the application.
    /// </summary>
    extern Tools::SingleCall g_profileOnce;
    extern std::filesystem::path const WILDCARD;
    extern std::filesystem::path g_profilePath;
    constexpr size_t
        FILE_MAN_STATE_SYSTEM = 2048,
        FILE_MAN_STATE_FREE = FILE_MAN_STATE_SYSTEM,
        FILE_MAN_STATE_LOAD_BOOT = 4096,
        FILE_MAN_STATE_EXCEPTION = 8192,
        FILE_MAN_STATE_READY = 16348;
    /// <summary>
    /// Current state of the File Loader/Searcher.
    /// </summary>
    extern std::atomic_size_t g_fileManagerState;

    /// <summary>
    /// Queries filenames and file sizes of assets.
    /// </summary>
    struct TaskFileSearcherGeneric : Threads::ThreadPool::ITask
    {
        friend FileRefHolder;
        friend TaskFileHolder;
        friend TaskFileHolderGeneric;

        ~TaskFileSearcherGeneric() override;
        TaskFileSearcherGeneric() = delete;
        TaskFileSearcherGeneric(TaskFileSearcherGeneric const&) = delete;
        TaskFileSearcherGeneric& operator=(TaskFileSearcherGeneric const&) = delete;
        TaskFileSearcherGeneric(TaskFileSearcherGeneric&&) = delete;
        TaskFileSearcherGeneric& operator=(TaskFileSearcherGeneric&&) = delete;

        /// <summary>
        /// Paths with wildcards to load.
        /// </summary>
        void RunSearch(
            Kernel::VectorPath searchPaths);
        /// <summary>
        /// Adds a reference to a file for processing (not yet completed).
        /// </summary>
        void WaitForStateCompletion() noexcept;

    protected:
        static std::filesystem::path GetFontPath(std::string const& fontFace);
        void IncrementRefCount() noexcept;
        virtual void OnStateChange() noexcept = 0;
        virtual uint32_t SetShaderResourceViewsCount() = 0;

        /// <summary>
        /// Asset-loading threads operate without blocking synchronization.
        /// </summary>
        void OnFinish() noexcept;
        void OnFinishRaw() noexcept;
        /// <summary>
        /// Defines the signature required to implement a file processing function.
        /// </summary>
        using FnProcessFileHolder = void (*)(TaskFileHolderGeneric& file);
        /// <summary>
        /// Maps a file extension to its corresponding processing function.
        /// </summary>
        using MapInterpreter = Kernel::UnorderedMapWString<FnProcessFileHolder const>;
        /// <summary>
        /// Collection of mappings from file extensions to their implemented loading functions.
        /// </summary>
        using InitializerListFns = std::initializer_list<MapInterpreter::value_type>;

        /// <summary>
        // Defines state machine handlers for processing different file extensions.
        /// </summary>
        TaskFileSearcherGeneric(
            InitializerListFns interpreter,
            Safety::SafetyState& cipher,
            Threads::ThreadPool& threadPool);

        /// <summary>
        /// Caution: invoking this function mutates the object state and updates a global variable.
        /// </summary>
        /// <returns>Returns true if there are no remaining references and the state machine should transition to another state.</returns>
        bool DecrementIfReferenced() noexcept;
        void SetCalled() noexcept;

    private:
        Kernel::Me<TaskFileSearcherGeneric> const c_me;
        long long volatile m_stateReferenceCount = 0;
        std::atomic_bool m_called;
        MapInterpreter const c_interpreter;
        Threads::ThreadPool& m_threadPool;
        Safety::SafetyState& m_cipher;
    } extern* g_fileSearcherGeneric;

    /// <summary>
    /// Encapsulates loading and storage of a binary file in memory.
    /// A generic file holder for clear or encoded asset files.
    /// </summary>
    struct __declspec(novtable) TaskFileHolderGeneric : Threads::ThreadPool::ITask
    {
        TaskFileHolderGeneric(
            TaskFileSearcherGeneric* const fileSearcher,
            std::filesystem::path&& filePath) noexcept;
        TaskFileHolderGeneric() = delete;
        TaskFileHolderGeneric(TaskFileHolderGeneric const&) = delete;
        TaskFileHolderGeneric& operator=(TaskFileHolderGeneric const&) = delete;
        TaskFileHolderGeneric(TaskFileHolderGeneric&&) = delete;
        TaskFileHolderGeneric& operator=(TaskFileHolderGeneric&&) = delete;

        std::wstring GetWFilename() const; // The filename without the extension
        std::string GetFilename() const;   // The filename without the extension
        bool HasArchive() const noexcept;
        Kernel::SpanConstBytes const GetSpan() const noexcept;
        Kernel::VectorBytes GetVector();
        /// <summary>
        /// Gets LPSTR + blob
        /// Returns std::string_view + blob's span
        /// Warning: temporary storage
        /// </summary>
        struct Split
        {
            template <typename V = Kernel::SpanConstBytes>
            Split(
                V const& sourceSpan) noexcept : c_stringView{reinterpret_cast<char const*>(sourceSpan.data())},
                                                c_span{
                                                    sourceSpan.subspan(c_stringView.length() + 1,
                                                                       sourceSpan.size() - c_stringView.length() - 1)}
            {}
            std::wstring UTF8ToUnicode() const;

            std::string_view const c_stringView;
            Kernel::SpanConstBytes const c_span;
        };
        /// <summary>
        /// Splits the file’s data vector into two parts: a string from the beginning and a binary blob from the end.
        /// </summary>
        /// <returns>Pairs a string view with a following binary blob span.</returns>
        inline Split GetSplit() const noexcept
        {
            return GetSpan();
        }

        /// <summary>
        /// Returns intialized IStream Com
        /// </summary>
        Kernel::PtrIStream GetComIStreamTemp() const;
        Kernel::PtrIStream GetComIStreamOnCopy() const;
        /// <summary>
        /// The single file processor
        /// </summary>
        virtual void OnFile() = 0;
        void Run() final;

        /// <summary>
        /// Binary data block stored in a compressed form (LZMA).
        /// </summary>
        VectorBytesArchive m_archiveBuffer;

    protected:
        TaskFileHolderGeneric(
            TaskFileSearcherGeneric* const fileSearcher,
            std::filesystem::path&& filePath,
            DWORD const fileSize,
            bool const ifDelete) noexcept;

        /// <summary>
        /// Binary clear data block=.
        /// </summary>
        Kernel::VectorBytes m_outputBuffer;
        Microsoft::WRL::ComPtr<TaskFileSearcherGeneric> m_fileSearcher;

    public:
        std::filesystem::path const c_path;

    protected:
        uint32_t const c_sizeOfBuffer;
    };

    /// <summary>
    /// An encrypted version of the file holder.
    /// </summary>
    struct TaskFileHolder : TaskFileHolderGeneric
    {
        using TaskFileHolderGeneric::TaskFileHolderGeneric;

    private:
        /// <summary>
        /// The single file processor.
        /// </summary>
        void OnFile() final; // Loads declared file into the virtual memory
    };

    struct FileRefHolder final : TaskFileHolder
    {
        FileRefHolder(
            TaskFileSearcherGeneric* fileSearcher,
            std::filesystem::path&& filePath,
            DWORD const fileSize) noexcept;
        ~FileRefHolder() override;
        FileRefHolder() = delete;
        FileRefHolder(FileRefHolder const&) = delete;
        FileRefHolder& operator=(FileRefHolder const&) = delete;
        FileRefHolder(FileRefHolder&&) = delete;
        FileRefHolder& operator=(FileRefHolder&&) = delete;
    };
    void DropProfile() noexcept;

    struct FileHandleCount final : FileHandle
    {
        FileHandleCount(
            Kernel::VectorPath const& searchFolders);
        void OnFindFile(
            std::filesystem::path const& selectedFolder,
            WIN32_FIND_DATA findFileData) final;
        void OnFindDirectory(
            std::filesystem::path const& selectedFolder,
            WIN32_FIND_DATA findFileData) final;
        [[nodiscard]]
        operator uint32_t() const;

    private:
        FileHandleCount(
            DummyFolderParameter,
            Kernel::VectorPath const& searchFolders);

        uint32_t m_count;
    };

    auto const LOADER_MESH = [](TaskFileHolderGeneric& file)
    {
        Monad::Repositories::g_repositoryGeneric->m_meshes.Insert(
            file.GetFilename(),
            file.GetSpan());
    };

    auto const LOADER_PCM = [](TaskFileHolderGeneric& file)
    {
        Audio::g_persistentAudio->CreateSound(
            Cue(file.GetFilename()),
            file.GetVector());
    };

    auto const LOADER_MP3 = [](TaskFileHolderGeneric& file)
    {
        if (file.c_path.extension() == ".mp3")
            g_onceToLoadMP3.test_and_set();
        Audio::g_persistentAudio->CreateStream(
            Cue('$' + file.GetFilename()),
            file.GetComIStreamOnCopy().Get());
    };

    auto const LOADER_TEX = [](TaskFileHolderGeneric& file)
    {
        Repositories::g_repositoryGeneric->m_shaderResources.Insert(
            file.GetFilename(),
            file.GetSpan());
    };

    auto const LOADER_FONT = [](TaskFileHolderGeneric& file)
    {
        auto const canonicalSplit = file.GetSplit();
        Fonts::LoadXMLFont(
            Kernel::SpanConstBytes(canonicalSplit.c_stringView).GetComIStreamTemp().Get(),
            file.GetFilename());
        Repositories::g_repositoryGeneric->m_shaderResources.Insert(
            file.GetFilename(),
            canonicalSplit.c_span);
    };

    auto const LOADER_VS_IL = [](TaskFileHolderGeneric& file)
    {
        auto const canonicalSplit = file.GetSplit();
        Repositories::g_repositoryGeneric->m_vs.Insert(
            file.GetFilename(),
            canonicalSplit.c_span,
            std::string(canonicalSplit.c_stringView));
    };

    auto const LOADER_PS = [](TaskFileHolderGeneric& file)
    {
        Repositories::g_repositoryGeneric->m_ps.Insert(file.GetFilename(), file.GetVector());
    };

    auto const LOADER_DUMMY = []([[maybe_unused]] TaskFileHolderGeneric& file) {};
} // namespace Monad::Files
