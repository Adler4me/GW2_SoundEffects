#pragma once

#include "miniaudio\miniaudio.h"
#include <cstddef>
#include <memory>
#include <random>
#include <string>
#include <unordered_map>
#include <vector>

#include "Settings.h"

namespace SoundEffects
{

    class AudioManager
    {
    public:

        bool Initialize();
        void Shutdown();

        // Always appends a slot for this event so that its sound indices
        // stay aligned with the file indices stored in Settings.
        bool Load(SoundEvent event, const std::wstring& path);
        void ClearSounds();
		void ClearSound(SoundEvent event);
        bool PlayRandom(SoundEvent event);
        bool Play(SoundEvent event, std::size_t index);
        void SetVolume(SoundEvent event, float volume);
        void Stop(SoundEvent event);
        void StopAll();
        void RemoveSound(SoundEvent event, std::size_t index);

    private:

        struct Sound
        {
            ma_sound sound{};
            bool loaded = false;
        };

        static bool Start(Sound& sound);
        void StopAllFor(SoundEvent event);

        ma_engine engine_{};

        // unique_ptr keeps every ma_sound at a stable address: the engine holds
        // pointers into it, so it must never be moved by a vector reallocation.
        std::unordered_map<SoundEvent, std::vector<std::unique_ptr<Sound>>> sounds_;
        std::unordered_map<SoundEvent, float> volumes_;

        std::mt19937 random_{ std::random_device{}() };

        bool initialized_ = false;
    };

}
