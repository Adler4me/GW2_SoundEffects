#pragma once

#include "miniaudio\miniaudio.h"
#include <string>
#include <unordered_map>

#include "Settings.h"

namespace SoundEffects
{

    class AudioManager
    {
    public:

        bool Initialize();
        void Shutdown();

        bool Load(SoundEvent event, const std::wstring& path);
        void ClearSounds();
		void ClearSound(SoundEvent event);
        bool Play(SoundEvent event);
        void SetVolume(SoundEvent event, float volume);
        void Stop(SoundEvent event);
        void StopAll();

    private:

        struct Sound
        {
            ma_sound sound{};
            bool loaded = false;
        };

        ma_engine engine_{};

        std::unordered_map<SoundEvent, Sound> sounds_;

        bool initialized_ = false;
    };

}