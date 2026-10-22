#include "Settings.h"
#include "nlohmann/json.hpp"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <string.h>
#include <windows.h>


using json = nlohmann::json;


namespace SoundEffects
{
    //Helper Function
    static std::wstring UTF8ToWString(const std::string& str)
    {
        if (str.empty())
            return {};

        int len = MultiByteToWideChar(
            CP_UTF8,
            0,
            str.c_str(),
            static_cast<int>(str.size()),
            nullptr,
            0
        );

        if (len <= 0)
            return {};

        std::wstring result(len, L'\0');

        MultiByteToWideChar(
            CP_UTF8,
            0,
            str.c_str(),
            static_cast<int>(str.size()),
            result.data(),
            len
        );

        return result;
    }

    static std::string WStringToUTF8(const std::wstring& wstr)
    {
        if (wstr.empty())
            return {};

        int len = WideCharToMultiByte(
            CP_UTF8,
            0,
            wstr.c_str(),
            static_cast<int>(wstr.size()),
            nullptr,
            0,
            nullptr,
            nullptr
        );

        if (len <= 0)
            return {};

        std::string result(len, '\0');

        WideCharToMultiByte(
            CP_UTF8,
            0,
            wstr.c_str(),
            static_cast<int>(wstr.size()),
            result.data(),
            len,
            nullptr,
            nullptr
        );

        return result;
    }

    // Windows paths are case-insensitive
    static bool SamePath(const std::wstring& a, const std::wstring& b)
    {
        return _wcsicmp(a.c_str(), b.c_str()) == 0;
    }

    static std::string EventToString(SoundEvent e)
    {
        switch (e)
        {
        case SoundEvent::Dead:        return "Dead";
        case SoundEvent::Downed:      return "Downed";
        case SoundEvent::Combat:      return "Combat";
        case SoundEvent::Swimming:    return "Swimming";
        case SoundEvent::Underwater:  return "Underwater";
        case SoundEvent::Gliding:     return "Gliding";
        case SoundEvent::Flying:      return "Flying";
        }

        return {};
    }

    void Settings::ResetSoundBindings()
    {
        for (auto& [event, sound] : sounds)
        {
            sound.paths.clear();
        }

        Save(filename_);
    }

    bool Settings::Load(const std::string& file)
    {
        filename_ = file;
        std::filesystem::path p(file);

        std::ifstream fs(p);

        if (!fs)
        {
            // try to create default file
            Save(file);
            return false;
        }

        json j;
        fs >> j;


        for (auto& [key, value] : j.items())
        {
            for (int i = 0; i <= (int)SoundEvent::Flying; i++)
            {
                SoundEvent e = static_cast<SoundEvent>(i);

                if (EventToString(e) != key)
                    continue;

                SoundInfo& sound = sounds[e];
                sound.paths.clear();

                if (!value.is_object())
                    break;

                if (value.contains("Files") && value["Files"].is_array())
                {
                    for (const auto& entry : value["Files"])
                    {
                        if (!entry.is_string())
                            continue;

                        auto path = UTF8ToWString(entry.get<std::string>());

                        if (!path.empty() && sound.paths.size() < MaxFilesPerEvent)
                            sound.paths.push_back(path);
                    }
                }
                else if (value.contains("Path") && value["Path"].is_string())
                {
                    // Legacy schema: a single file per event
                    auto path = UTF8ToWString(value["Path"].get<std::string>());

                    if (!path.empty())
                        sound.paths.push_back(path);
                }

                if (value.contains("Volume") && value["Volume"].is_number_integer())
                {
                    sound.volume = std::clamp(value["Volume"].get<int>(), 1, 100);
                }

                if (value.contains("Enabled") && value["Enabled"].is_boolean())
                {
                    sound.enabled = value["Enabled"].get<bool>();
                }

                break;
            }
        }


        return true;
    }



    bool Settings::Save(const std::string& file)
    {
        json j;

        for (auto& [event, soundInfo] : sounds)
        {
            json files = json::array();

            for (const auto& path : soundInfo.paths)
            {
                files.push_back(WStringToUTF8(path));
            }

            j[EventToString(event)] =
            {
                {"Files", files},
                {"Volume", soundInfo.volume},
                {"Enabled", soundInfo.enabled}
            };
        }


        std::ofstream fs(file);

        if (!fs)
            return false;


        fs << j.dump(4);

        return true;
    }

    const std::vector<std::wstring>& Settings::GetSoundPaths(SoundEvent event) const
    {
        static const std::vector<std::wstring> empty;

        auto it = sounds.find(event);

        if (it != sounds.end())
            return it->second.paths;

        return empty;
    }


    std::size_t Settings::AddSoundPaths(SoundEvent event, const std::vector<std::wstring>& paths)
    {
        auto& sound = sounds[event];
        std::size_t added = 0;

        for (const auto& path : paths)
        {
            if (path.empty())
                continue;

            if (sound.paths.size() >= MaxFilesPerEvent)
                break;

            bool duplicate = std::any_of(
                sound.paths.begin(),
                sound.paths.end(),
                [&path](const std::wstring& existing) { return SamePath(existing, path); });

            if (duplicate)
                continue;

            sound.paths.push_back(path);
            ++added;
        }

        if (added > 0)
            Save(filename_);

        return added;
    }

    void Settings::RemoveSoundPath(SoundEvent event, std::size_t index)
    {
        auto it = sounds.find(event);

        if (it == sounds.end() || index >= it->second.paths.size())
            return;

        it->second.paths.erase(it->second.paths.begin() + index);

        Save(filename_);
    }

    std::size_t Settings::PruneMissingFiles()
    {
        std::size_t removed = 0;

        for (auto& [event, sound] : sounds)
        {
            auto& paths = sound.paths;

            auto newEnd = std::remove_if(
                paths.begin(),
                paths.end(),
                [](const std::wstring& path)
                {
                    std::error_code ec;
                    return !std::filesystem::exists(std::filesystem::path(path), ec);
                });

            removed += static_cast<std::size_t>(std::distance(newEnd, paths.end()));
            paths.erase(newEnd, paths.end());
        }

        if (removed > 0)
            Save(filename_);

        return removed;
    }

    void Settings::SetSoundEnabled(SoundEvent event, bool enabled)
    {
        sounds[event].enabled = enabled;
        Save(filename_);
    }

    bool Settings::IsSoundEnabled(SoundEvent event) const
    {
        auto it = sounds.find(event);

        if (it != sounds.end())
        {
            return it->second.enabled;
        }

        return false;
    }
    int Settings::GetVolume(SoundEvent event) const
    {
        auto it = sounds.find(event);

        if (it != sounds.end())
            return it->second.volume;

        return 100;
    }
    void Settings::SetVolume(SoundEvent event, int volume)
    {
        volume = std::clamp(volume, 1, 100);

        sounds[event].volume = volume;

        Save(filename_);
    }
}
