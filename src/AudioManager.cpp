#include <Windows.h>
#include "AudioManager.h"

namespace SoundEffects
{
    static const char* SoundEventToString(SoundEvent event)
    {
        switch (event)
        {
        case SoundEvent::Dead:       return "Dead";
        case SoundEvent::Downed:     return "Downed";
        case SoundEvent::Combat:     return "Combat";
        case SoundEvent::Swimming:   return "Swimming";
        case SoundEvent::Underwater: return "Underwater";
        case SoundEvent::Gliding:    return "Gliding";
        case SoundEvent::Flying:     return "Flying";
        }

        return "Unknown";
    }

    static std::string wstring_to_string(const std::wstring& wstr)
    {
        if (wstr.empty())
            return {};

        int required = WideCharToMultiByte(
            CP_ACP,
            0,
            wstr.c_str(),
            -1,
            nullptr,
            0,
            nullptr,
            nullptr
        );

        std::string result(required - 1, '\0');

        WideCharToMultiByte(
            CP_ACP,
            0,
            wstr.c_str(),
            -1,
            result.data(),
            required,
            nullptr,
            nullptr
        );

        return result;
    }

    bool AudioManager::Initialize()
    {
        if (ma_engine_init(nullptr, &engine_) != MA_SUCCESS)
            return false;

        initialized_ = true;
        return true;
    }


    void AudioManager::Shutdown()
    {
        for (auto& [event, sound] : sounds_)
        {
            if (sound.loaded)
            {
                ma_sound_uninit(&sound.sound);
                sound.loaded = false;
            }
        }

        sounds_.clear();

        if (initialized_)
        {
            ma_engine_uninit(&engine_);
            initialized_ = false;
        }
    }

    bool AudioManager::Load(SoundEvent event, const std::wstring& path)
    {
        std::string path_str = wstring_to_string(path);

        auto& sound = sounds_[event];

        ma_result result = ma_sound_init_from_file(
            &engine_,
            path_str.c_str(),
            MA_SOUND_FLAG_DECODE,
            nullptr,
            nullptr,
            &sound.sound
        );

        if (result != MA_SUCCESS)
        {
            return false;
        }

        sound.loaded = true;
        return true;
    }


    bool AudioManager::Play(SoundEvent event)
    {
        auto it = sounds_.find(event);

        if (it == sounds_.end() || !it->second.loaded)
            return false;

        if (ma_sound_is_playing(&it->second.sound))
            return true;

        ma_sound_seek_to_pcm_frame(
            &it->second.sound,
            0
        );

        return ma_sound_start(&it->second.sound) == MA_SUCCESS;
    }

    void AudioManager::SetVolume(SoundEvent event, float volume)
    {
        auto it = sounds_.find(event);

        if (it != sounds_.end() && it->second.loaded)
        {
            ma_sound_set_volume(&it->second.sound, volume);
        }
    }


    void AudioManager::Stop(SoundEvent event)
    {
        auto it = sounds_.find(event);

        if (it != sounds_.end() && it->second.loaded)
        {
            ma_sound_stop(&it->second.sound);
        }
    }

    void AudioManager::StopAll()
    {
        for (auto& [event, soundInfo] : sounds_)
        {
            if (soundInfo.loaded)
            {
                ma_sound_stop(&soundInfo.sound);
                ma_sound_seek_to_pcm_frame(
                    &soundInfo.sound,
                    0
                );
            }
        }
    }

    void AudioManager::ClearSounds()
    {
        for (auto& [event, soundInfo] : sounds_)
        {
            if (soundInfo.loaded)
            {
                ma_sound_uninit(&soundInfo.sound);
                soundInfo.loaded = false;
            }
        }

        sounds_.clear();
    }
    void AudioManager::ClearSound(SoundEvent event)
    {
		auto it = sounds_.find(event);
		if (it != sounds_.end() && it->second.loaded)
		{
			ma_sound_uninit(&it->second.sound);
			it->second.loaded = false;
			sounds_.erase(it);
		}
    }
}