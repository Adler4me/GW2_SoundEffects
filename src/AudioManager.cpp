#include <Windows.h>
#include "AudioManager.h"

namespace SoundEffects
{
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
        ClearSounds();

        if (initialized_)
        {
            ma_engine_uninit(&engine_);
            initialized_ = false;
        }
    }


    bool AudioManager::Load(SoundEvent event, const std::wstring& path)
    {
        std::string path_str = wstring_to_string(path);

        auto sound = std::make_unique<Sound>();

        ma_result result = ma_sound_init_from_file(
            &engine_,
            path_str.c_str(),
            MA_SOUND_FLAG_DECODE,
            nullptr,
            nullptr,
            &sound->sound
        );

        sound->loaded = (result == MA_SUCCESS);

        if (sound->loaded)
        {
            auto volumeIt = volumes_.find(event);
            ma_sound_set_volume(&sound->sound, volumeIt != volumes_.end() ? volumeIt->second : 1.0f);
        }

        // Keep one slot per bound file even when decoding fails, so that
        // settings indices and sound indices never drift apart.
        sounds_[event].push_back(std::move(sound));

        return result == MA_SUCCESS;
    }


    bool AudioManager::Start(Sound& sound)
    {
        if (!sound.loaded)
            return false;

        ma_sound_seek_to_pcm_frame(&sound.sound, 0);

        return ma_sound_start(&sound.sound) == MA_SUCCESS;
    }


    bool AudioManager::PlayRandom(SoundEvent event)
    {
        auto it = sounds_.find(event);

        if (it == sounds_.end() || it->second.empty())
            return false;

        auto& list = it->second;

        // Ignore the trigger while anything for this event is still playing,
        // so fast state toggles don't stack up voices.
        for (auto& sound : list)
        {
            if (sound->loaded && ma_sound_is_playing(&sound->sound))
                return true;
        }

        std::uniform_int_distribution<std::size_t> pick(0, list.size() - 1);

        return Start(*list[pick(random_)]);
    }


    bool AudioManager::Play(SoundEvent event, std::size_t index)
    {
        auto it = sounds_.find(event);

        if (it == sounds_.end() || index >= it->second.size() || !it->second[index]->loaded)
            return false;

        // A preview is explicit user intent: silence the rest of this event first.
        StopAllFor(event);

        return Start(*it->second[index]);
    }


    void AudioManager::SetVolume(SoundEvent event, float volume)
    {
        volumes_[event] = volume;

        auto it = sounds_.find(event);

        if (it == sounds_.end())
            return;

        for (auto& sound : it->second)
        {
            if (sound->loaded)
                ma_sound_set_volume(&sound->sound, volume);
        }
    }


    void AudioManager::Stop(SoundEvent event)
    {
        StopAllFor(event);
    }


    void AudioManager::StopAllFor(SoundEvent event)
    {
        auto it = sounds_.find(event);

        if (it == sounds_.end())
            return;

        for (auto& sound : it->second)
        {
            if (sound->loaded)
                ma_sound_stop(&sound->sound);
        }
    }


    void AudioManager::StopAll()
    {
        for (auto& [event, list] : sounds_)
        {
            for (auto& sound : list)
            {
                if (sound->loaded)
                {
                    ma_sound_stop(&sound->sound);
                    ma_sound_seek_to_pcm_frame(&sound->sound, 0);
                }
            }
        }
    }

    void AudioManager::ClearSounds()
    {
        for (auto& [event, list] : sounds_)
        {
            for (auto& sound : list)
            {
                if (sound->loaded)
                {
                    ma_sound_uninit(&sound->sound);
                    sound->loaded = false;
                }
            }
        }

        sounds_.clear();
    }

    void AudioManager::ClearSound(SoundEvent event)
    {
        auto it = sounds_.find(event);

        if (it == sounds_.end())
            return;

        for (auto& sound : it->second)
        {
            if (sound->loaded)
            {
                ma_sound_uninit(&sound->sound);
                sound->loaded = false;
            }
        }

        sounds_.erase(it);
    }

    void AudioManager::RemoveSound(SoundEvent event, std::size_t index)
    {
        auto it = sounds_.find(event);

        if (it == sounds_.end() || index >= it->second.size())
            return;

        auto& sound = it->second[index];

        if (sound->loaded)
        {
            ma_sound_stop(&sound->sound);
            ma_sound_uninit(&sound->sound);
            sound->loaded = false;
        }

        it->second.erase(it->second.begin() + index);
    }
}
