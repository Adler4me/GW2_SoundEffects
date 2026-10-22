#pragma once

#include <atomic>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include <windows.h>

namespace SoundEffects
{
    class FileDialog
    {
    public:
        // Starts the picker on a worker thread so the game loop is never blocked.
        // Returns false if a picker is already open.
        static bool BeginOpenAudioFiles();

        // Call from the UI thread once per frame. Returns true and fills outPaths
        // on the frame the picker finishes.
        static bool Poll(std::vector<std::wstring>& outPaths);

        // Joins a still-running picker thread; call before the DLL is unloaded.
        static void Shutdown();

    private:
        static void Worker(HWND owner);

        static std::thread worker_;
        static std::mutex mutex_;
        static std::vector<std::wstring> result_;
        static std::atomic<bool> busy_;
        static std::atomic<bool> hasResult_;
    };
}
