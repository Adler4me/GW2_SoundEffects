#include "App.h"

#include "Globals.h"
#include "imgui/imgui.h"
#include <filesystem>
namespace SoundEffects
{
    // Option window render control
    static bool showCharacterStateWindow = false;
    static bool showMoreState = false;

    // helper function
    static std::string UTF16ToUTF8(const std::wstring& wstr);

	// Helper class to manage font scope
    struct FontScope
    {
        explicit FontScope(ImFont* font) : active(font != nullptr)
        {
            if (active) ImGui::PushFont(font);
        }
        ~FontScope()
        {
            if (active) ImGui::PopFont();
        }
        bool active;
    };

    //-----------------------------------------------------------

    App::App(AddonAPI* api) : api_(api)
    {
    }

    App::~App()
    {
        Shutdown();
    }

    void App::Initialize()
    {
        const char* AddonPath = api_->Paths.GetAddonDirectory("SoundEffects");
        std::filesystem::create_directories(AddonPath);
        settings_.Load(AddonPath + std::string("/Settings.json"));

        std::size_t pruned = settings_.PruneMissingFiles();

        if (pruned > 0)
        {
            std::string message = "Removed " + std::to_string(pruned) + " missing audio file binding(s) from settings.";
            api_->Log(ELogLevel_WARNING, "SoundEffects", message.c_str());
        }

        audioManager_.Initialize();

        for (int i = 0; i <= static_cast<int>(SoundEvent::Flying); i++)
        {
            SoundEvent event = static_cast<SoundEvent>(i);

            // Set the volume before loading so every decoded sound inherits it
            audioManager_.SetVolume(event, settings_.GetVolume(event) / 100.0f);

            for (const auto& path : settings_.GetSoundPaths(event))
            {
                audioManager_.Load(event, path);
            }
        }
        api_->Fonts.Get(Globals::FontIdentifier, FontLoaded);
        if (isChineseUI)
        {
            api_->Log(ELogLevel_INFO, "SoundEffects", "ChineseUI is enabled.");
        }
    }

    void App::Shutdown()
    {
		FileDialog::Shutdown();
		audioManager_.Shutdown();
		api_->Fonts.Release(Globals::FontIdentifier, FontLoaded);
		chineseFont_ = nullptr;
    }


    void App::Render()
    {
        PollFileDialog();

        FontScope scope(chineseFont_);

        if (showCharacterStateWindow)
        {
            if (isChineseUI)
            {
                ImGui::Begin("人物状态面板", &showCharacterStateWindow);
                ImGui::Text("活着: %s", character_.IsAlive ? "是" : "否");
                ImGui::Text("倒地: %s", character_.IsDowned ? "是" : "否");
                ImGui::Text("战斗中: %s", character_.IsInCombat ? "是" : "否");
                ImGui::Text("游泳: %s", character_.IsSwimming ? "是" : "否");
                ImGui::Text("水下: %s", character_.IsUnderwater ? "是" : "否");
                ImGui::Text("滑翔: %s", character_.IsGliding ? "是" : "否");
                ImGui::Text("飞行: %s", character_.IsFlying ? "是" : "否");
            }
            else
            {
                ImGui::Begin("Character State", &showCharacterStateWindow);
                ImGui::Text("Alive: %s", character_.IsAlive ? "Yes" : "No");
                ImGui::Text("Downed: %s", character_.IsDowned ? "Yes" : "No");
                ImGui::Text("In Combat: %s", character_.IsInCombat ? "Yes" : "No");
                ImGui::Text("Swimming: %s", character_.IsSwimming ? "Yes" : "No");
                ImGui::Text("Underwater: %s", character_.IsUnderwater ? "Yes" : "No");
                ImGui::Text("Gliding: %s", character_.IsGliding ? "Yes" : "No");
                ImGui::Text("Flying: %s", character_.IsFlying ? "Yes" : "No");
            }

            ImGui::End();
        }

    }

    void App::Tick()
    {
        if (!RTAPIData || RTAPIData->GameState != RTAPI::EGameState::Gameplay)
            return;

        character_.Update();

		// When player dies from falling (or any other instant deaths i'm not awear of)
		// IsAlive will be false and IsDowned will be true (it triggers both Dead sound and downed sound)
        // ergo we need to check for death first
        if (!character_.IsAlive && previousState_.Alive)
        {
            if (settings_.IsSoundEnabled(SoundEvent::Dead))
            {
                audioManager_.PlayRandom(SoundEvent::Dead);
            }
        }
		// Only play the downed sound if the character is alive and has just become downed
        else if (character_.IsAlive && character_.IsDowned && !previousState_.Downed)
        {
            if (settings_.IsSoundEnabled(SoundEvent::Downed))
            {
                audioManager_.PlayRandom(SoundEvent::Downed);
            }
        }

        if (character_.IsInCombat && !previousState_.Combat)
        {
            if (settings_.IsSoundEnabled(SoundEvent::Combat))
            {
                audioManager_.PlayRandom(SoundEvent::Combat);
            }
        }

		if (character_.IsSwimming && !previousState_.Swimming)
		{
			if (settings_.IsSoundEnabled(SoundEvent::Swimming))
			{
				audioManager_.PlayRandom(SoundEvent::Swimming);
			}
		}

		if (character_.IsUnderwater && !previousState_.Underwater)
		{
			if (settings_.IsSoundEnabled(SoundEvent::Underwater))
			{
				audioManager_.PlayRandom(SoundEvent::Underwater);
			}
		}

		if (character_.IsGliding && !previousState_.Gliding)
		{
			if (settings_.IsSoundEnabled(SoundEvent::Gliding))
			{
				audioManager_.PlayRandom(SoundEvent::Gliding);
			}
		}

		if (character_.IsFlying && !previousState_.Flying)
		{
			if (settings_.IsSoundEnabled(SoundEvent::Flying))
			{
				audioManager_.PlayRandom(SoundEvent::Flying);
			}
		}

		// Save the current state as the previous state for the next tick
        previousState_.Alive = character_.IsAlive;
        previousState_.Downed = character_.IsDowned;
        previousState_.Combat = character_.IsInCombat;
		previousState_.Swimming = character_.IsSwimming;
		previousState_.Underwater = character_.IsUnderwater;
		previousState_.Gliding = character_.IsGliding;
		previousState_.Flying = character_.IsFlying;
    }

    void App::PollFileDialog()
    {
        std::vector<std::wstring> files;

        if (!FileDialog::Poll(files))
            return;

        if (!pendingAddEvent_)
            return;

        SoundEvent event = *pendingAddEvent_;
        pendingAddEvent_.reset();

        if (files.empty())
            return;

        std::size_t added = settings_.AddSoundPaths(event, files);
        const auto& paths = settings_.GetSoundPaths(event);

        // Load only the newly appended entries; their indices match settings
        for (std::size_t i = paths.size() - added; i < paths.size(); ++i)
        {
            audioManager_.Load(event, paths[i]);
        }
    }

    void App::RenderOptions()
    {
        FontScope scope(chineseFont_);

        if (isChineseUI ? ImGui::Button("重置所有音效绑定") : ImGui::Button("Reset all sound bindings"))
		{
			settings_.ResetSoundBindings();
            audioManager_.StopAll();
            audioManager_.ClearSounds();
		}
        if (isChineseUI ? ImGui::Button("停止所有音效") : ImGui::Button("Stop all sounds"))
		{
            audioManager_.StopAll();
		}
        DrawSoundBind(isChineseUI ? "死亡音效" : "Death Sound", SoundEvent::Dead);
        DrawSoundBind(isChineseUI ? "倒地音效" : "Downed Sound", SoundEvent::Downed);
        DrawSoundBind(isChineseUI ? "进入战斗音效" : "Combat Start Sound", SoundEvent::Combat);
        ImGui::Text(isChineseUI ? "RTAPI状态: %s" : "RTAPI status: %s", RTAPIData ? (isChineseUI ? "已连接" : "Connected") : (isChineseUI ? "未连接" : "Not connected"));
        ImGui::Checkbox(isChineseUI ? "显示角色状态" : "Show character state", &showCharacterStateWindow);

        ImGui::Separator();
        ImGui::Checkbox(isChineseUI ? "更多状态" : "More state", &showMoreState);
        if (showMoreState)
        {
            ImGui::Text(isChineseUI ? "这些音效的触发方式属于非常容易反复切换的类型，请注意音频文件时长" :
                "These sound effects are prone to repeated triggering, please be mindful of the audio file durations.");
            DrawSoundBind(isChineseUI ? "游泳音效" : "Swimming Sound", SoundEvent::Swimming);
			DrawSoundBind(isChineseUI ? "水下音效" : "Underwater Sound", SoundEvent::Underwater);
			DrawSoundBind(isChineseUI ? "滑翔音效" : "Gliding Sound", SoundEvent::Gliding);
			DrawSoundBind(isChineseUI ? "飞行音效" : "Flying Sound", SoundEvent::Flying);
        }
    }

	//Checks if the font loaded contains Chinese characters and sets the isChineseUI flag accordingly
    void SoundEffects::App::FontLoaded(const char* aIdentifier, void* aFont)
    {
		if (strcmp(aIdentifier, Globals::FontIdentifier) == 0)
		{
            ImFont* f = static_cast<ImFont*>(aFont);
            if (f && f->FindGlyphNoFallback((ImWchar)0x7740) != nullptr)
            {
                chineseFont_ = f;
                App::isChineseUI = true;
            }
            else
            {
                chineseFont_ = nullptr;
                App::isChineseUI = false;
            }
		}
    }


    void App::DrawSoundBind(const char* name, SoundEvent event)
    {
        ImGui::PushID(static_cast<int>(event));

        bool enabled = settings_.IsSoundEnabled(event);
        int volume = settings_.GetVolume(event);

        if (ImGui::Checkbox("##enable", &enabled))
        {
            settings_.SetSoundEnabled(event, enabled);
        }
        ImGui::SameLine();

        ImGui::Text("%s:", name);
        ImGui::SameLine();
        ImGui::Text("(%d/%d)",
            static_cast<int>(settings_.GetSoundPaths(event).size()),
            static_cast<int>(Settings::MaxFilesPerEvent));

        if (settings_.GetSoundPaths(event).empty())
        {
            ImGui::Text(isChineseUI ? "未绑定" : "Not bound");
        }
        else
        {
            const auto& paths = settings_.GetSoundPaths(event);

            for (std::size_t i = 0; i < paths.size(); ++i)
            {
                ImGui::PushID(static_cast<int>(i));

                auto filename = std::filesystem::path(paths[i]).filename().wstring();

                ImGui::Bullet();
                ImGui::SameLine();
                ImGui::Text("%s", UTF16ToUTF8(filename).c_str());
                ImGui::SameLine();

                if (ImGui::SmallButton(isChineseUI ? "播放" : "Play"))
                {
                    audioManager_.Play(event, i);
                }

                ImGui::SameLine();

                if (ImGui::SmallButton(isChineseUI ? "移除" : "Remove"))
                {
                    audioManager_.RemoveSound(event, i);
                    settings_.RemoveSoundPath(event, i);

                    ImGui::PopID();

                    // The list shifted; stop iterating over it
                    break;
                }

                ImGui::PopID();
            }
        }

        const bool atCapacity = settings_.GetSoundPaths(event).size() >= Settings::MaxFilesPerEvent;

        // This ImGui build has no BeginDisabled, so dim the button and ignore clicks instead
        if (atCapacity)
            ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * 0.5f);

        if (ImGui::Button(isChineseUI ? "添加音频文件..." : "Add files...") && !atCapacity)
        {
            // The picker runs on a worker thread; results arrive via PollFileDialog()
            if (FileDialog::BeginOpenAudioFiles())
                pendingAddEvent_ = event;
        }

        if (atCapacity)
            ImGui::PopStyleVar();

        if (!settings_.GetSoundPaths(event).empty())
        {
            ImGui::SameLine();
            ImGui::SetNextItemWidth(120);

            if (ImGui::SliderInt(
                isChineseUI ? "音量" : "Volume",
                &volume,
                1,
                100))
            {
                settings_.SetVolume(event, volume);
                audioManager_.SetVolume(event, volume / 100.0f);
            }
        }

        ImGui::PopID();

        ImGui::Separator();
    }




    //-----------------------------------------------------------
    std::string UTF16ToUTF8(const std::wstring& wstr)
    {
        if (wstr.empty())
            return {};

        int size = WideCharToMultiByte(
            CP_UTF8,
            0,
            wstr.c_str(),
            -1,
            nullptr,
            0,
            nullptr,
            nullptr
        );

        std::string result(size - 1, 0);

        WideCharToMultiByte(
            CP_UTF8,
            0,
            wstr.c_str(),
            -1,
            result.data(),
            size,
            nullptr,
            nullptr
        );

        return result;
    }
}
