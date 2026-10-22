#include "FileSelectDialog.h"

#include <filesystem>
#include <windows.h>
#include <commdlg.h>

namespace SoundEffects
{
    std::thread FileDialog::worker_;
    std::mutex FileDialog::mutex_;
    std::vector<std::wstring> FileDialog::result_;
    std::atomic<bool> FileDialog::busy_{ false };
    std::atomic<bool> FileDialog::hasResult_{ false };

    // GetOpenFileNameW with OFN_ALLOWMULTISELECT fills a single buffer with either:
    //   - one selected file: its full path, followed by a NUL, or
    //   - several selected files: the directory path, then each file name,
    //     all NUL-separated and terminated by a double NUL.
    static std::vector<std::wstring> ParseMultiSelectBuffer(const std::vector<wchar_t>& buffer)
    {
        std::vector<std::wstring> paths;

        if (buffer.empty())
            return paths;

        const wchar_t* data = buffer.data();
        const std::size_t size = buffer.size();

        // End of the first NUL-terminated string
        std::size_t firstEnd = 0;

        while (firstEnd < size && data[firstEnd] != L'\0')
            ++firstEnd;

        // A second NUL right after the first string means a single selection:
        // the first string is the complete path.
        if (firstEnd + 1 >= size || data[firstEnd + 1] == L'\0')
        {
            if (firstEnd > 0)
                paths.emplace_back(data, firstEnd);

            return paths;
        }

        // Multiple selections: the first string is only the directory.
        const std::wstring directory(data, firstEnd);

        std::size_t start = firstEnd + 1;

        while (start < size && data[start] != L'\0')
        {
            std::size_t end = start;

            while (end < size && data[end] != L'\0')
                ++end;

            std::wstring name(data + start, end - start);

            paths.push_back((std::filesystem::path(directory) / name).wstring());

            start = end + 1;
        }

        return paths;
    }

    static std::vector<std::wstring> ShowPicker(HWND owner)
    {
        std::vector<wchar_t> filename(32768, L'\0');

        OPENFILENAMEW ofn{};
        ofn.lStructSize = sizeof(ofn);
        ofn.hwndOwner = owner;
        ofn.lpstrFile = filename.data();
        ofn.nMaxFile = static_cast<DWORD>(filename.size());

        ofn.lpstrFilter =
            L"Audio Files (*.mp3;*.wav;*.ogg)\0*.mp3;*.wav;*.ogg\0"
            L"All Files (*.*)\0*.*\0";

        ofn.Flags =
            OFN_FILEMUSTEXIST |
            OFN_PATHMUSTEXIST |
            OFN_ALLOWMULTISELECT |
            OFN_EXPLORER;

        if (!GetOpenFileNameW(&ofn))
        {
            return {};
        }

        return ParseMultiSelectBuffer(filename);
    }

    void FileDialog::Worker(HWND owner)
    {
        std::vector<std::wstring> files = ShowPicker(owner);

        {
            std::lock_guard<std::mutex> lock(mutex_);
            result_ = std::move(files);
        }

        hasResult_ = true;
        busy_ = false;
    }

    bool FileDialog::BeginOpenAudioFiles()
    {
        if (busy_.load())
            return false;

        // Reap the previous (already finished) worker before replacing it
        if (worker_.joinable())
            worker_.join();

        busy_ = true;
        hasResult_ = false;

        // Own the dialog to the game window so it stays above it
        HWND owner = FindWindowA(nullptr, "Guild Wars 2");

        if (!owner)
            owner = GetForegroundWindow();

        worker_ = std::thread(&FileDialog::Worker, owner);

        return true;
    }

    bool FileDialog::Poll(std::vector<std::wstring>& outPaths)
    {
        if (!hasResult_.load())
            return false;

        hasResult_ = false;

        std::lock_guard<std::mutex> lock(mutex_);
        outPaths = std::move(result_);
        result_.clear();

        return true;
    }

    void FileDialog::Shutdown()
    {
        if (worker_.joinable())
            worker_.join();
    }

}
