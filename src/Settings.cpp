#include "Settings.h"
#include "nlohmann/json.hpp"
#include <fstream>
#include <windows.h>
#include <filesystem>
#include <algorithm>


using json = nlohmann::json;


namespace SoundEffects
{
    //Helper Function
    static std::wstring UTF8ToWString(const std::string& str)
    {
        int len = MultiByteToWideChar(
            CP_UTF8,
            0,
            str.c_str(),
            -1,
            nullptr,
            0
        );

        std::wstring result(len - 1, L'\0');

        MultiByteToWideChar(
            CP_UTF8,
            0,
            str.c_str(),
            -1,
            result.data(),
            len
        );

        return result;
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
            sound.name.clear();
            sound.path.clear();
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

                if (EventToString(e) == key)
                {
                    // value is UTF-8 string in JSON, convert to wstring
                    sounds[e].path = std::wstring();

                    if (value.is_object())
                    {
                        sounds[e].name = UTF8ToWString(value["Name"].get<std::string>());
                        sounds[e].path = UTF8ToWString(value["Path"].get<std::string>());

                        sounds[e].volume = value["Volume"].get<int>();
                        sounds[e].enabled = value["Enabled"].get<bool>();
                    }

                    break;
                }
            }
        }


        return true;
    }



    bool Settings::Save(const std::string& file)
    {
        json j;

        for (auto& [event, soundInfo] : sounds)
        {
            std::string utf8Path;

            if (!soundInfo.path.empty())
            {
                int len = WideCharToMultiByte(
                    CP_UTF8,
                    0,
                    soundInfo.path.c_str(),
                    (int)soundInfo.path.size(),
                    nullptr,
                    0,
                    nullptr,
                    nullptr
                );

                if (len > 0)
                {
                    utf8Path.resize(len);

                    WideCharToMultiByte(
                        CP_UTF8,
                        0,
                        soundInfo.path.c_str(),
                        (int)soundInfo.path.size(),
                        utf8Path.data(),
                        len,
                        nullptr,
                        nullptr
                    );
                }
            }

            std::filesystem::path fsPath(soundInfo.path);

            std::wstring filename = fsPath.filename().wstring();

            std::string utf8Name;

            if (!filename.empty())
            {
                int len = WideCharToMultiByte(
                    CP_UTF8,
                    0,
                    filename.c_str(),
                    (int)filename.size(),
                    nullptr,
                    0,
                    nullptr,
                    nullptr
                );

                utf8Name.resize(len);

                WideCharToMultiByte(
                    CP_UTF8,
                    0,
                    filename.c_str(),
                    (int)filename.size(),
                    utf8Name.data(),
                    len,
                    nullptr,
                    nullptr
                );
            }


            j[EventToString(event)] =
            {
                {"Name", utf8Name},
                {"Path", utf8Path},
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

    std::wstring Settings::GetSoundName(SoundEvent event) const
    {
        auto it = sounds.find(event);

        if (it != sounds.end())
            return it->second.name;

        return {};
    }

    std::wstring Settings::GetSoundPath(SoundEvent event) const
    {
        auto it = sounds.find(event);

        if (it != sounds.end())
            return it->second.path;

        return {};
    }



    void Settings::SetSoundPath(SoundEvent event, const std::wstring& path)
    {
        sounds[event].path = path;
        sounds[event].name = std::filesystem::path(path).filename().wstring();

        Save(filename_);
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