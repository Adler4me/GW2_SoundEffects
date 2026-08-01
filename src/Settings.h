#pragma once

#include <string>
#include <unordered_map>

namespace SoundEffects
{
    enum class SoundEvent
    {
        Dead,
        Downed,
        Combat,
        Swimming,
        Underwater,
        Gliding,
        Flying
    };

    struct SoundInfo
    {
        std::wstring name;
        std::wstring path;

        bool enabled = true;
        int volume = 100;
    };


    class Settings
    {
    public:

        bool Load(const std::string& file);
        bool Save(const std::string& file);

        std::wstring GetSoundName(SoundEvent event) const;

        std::wstring GetSoundPath(SoundEvent event) const;

        void SetSoundPath(SoundEvent event, const std::wstring& path);
        void ResetSoundBindings();

        void SetSoundEnabled(SoundEvent event, bool enabled);
		bool IsSoundEnabled(SoundEvent event) const;
		int GetVolume(SoundEvent event) const;
        float GetVolumeFactor(SoundEvent event) const;
        void SetVolume(SoundEvent event, int volume);

    private:

        std::unordered_map<SoundEvent, SoundInfo> sounds;

        std::string filename_;
    };
}