#pragma once

#include <array>
#include <memory>
#include <optional>
#include <string>

#include "Settings.h"
#include "nexus/Nexus.h"
#include "imgui/imgui.h"
#include "CharacterState.h"
#include "AudioManager.h"
#include "FileSelectDialog.h"

namespace SoundEffects
{
    class App
    {
    public:
        explicit App(AddonAPI* api);
        ~App();

        void Initialize();
        void Shutdown();
        void Render();
        void Tick();
        void RenderOptions();
		void DrawSoundBind(const char* name, SoundEvent event);

        static void FontLoaded(const char* aIdentifier, void* aFont);

    private:
        void PollFileDialog();

        AddonAPI* api_ = nullptr;
        static inline bool isChineseUI = false;
		static inline ImFont* chineseFont_ = nullptr;
        CharacterState character_;
        PreviousState previousState_;
		AudioManager audioManager_;
		Settings settings_;
        std::optional<SoundEvent> pendingAddEvent_;
    };
}
