#pragma once

#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>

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
        std::vector<std::wstring> paths;

        bool enabled = true;
        int volume = 100;
    };


    class Settings
    {
    public:

        static constexpr std::size_t MaxFilesPerEvent = 5;

        bool Load(const std::string& file);
        bool Save(const std::string& file);

        const std::vector<std::wstring>& GetSoundPaths(SoundEvent event) const;

        // Appends the given paths, skipping duplicates and stopping at MaxFilesPerEvent.
        // Returns the number of file bindings that were added.
        std::size_t AddSoundPaths(SoundEvent event, const std::vector<std::wstring>& paths);

        void RemoveSoundPath(SoundEvent event, std::size_t index);
        void ResetSoundBindings();

        // Drops bindings whose files no longer exist. Returns the number removed.
        std::size_t PruneMissingFiles();

        void SetSoundEnabled(SoundEvent event, bool enabled);
		bool IsSoundEnabled(SoundEvent event) const;
		int GetVolume(SoundEvent event) const;
        void SetVolume(SoundEvent event, int volume);

    private:

        std::unordered_map<SoundEvent, SoundInfo> sounds;

        std::string filename_;
    };
}
