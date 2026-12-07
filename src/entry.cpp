#include <memory>

#include "App.h"
#include "imgui/imgui.h"
#include "nexus/Nexus.h"
#include "RealtimeAPI/RTAPI.hpp"
#include "Globals.h"

namespace
{
    constexpr int AddonSignature = 10086;

    HMODULE SelfModule = nullptr;
    AddonAPI* Api = nullptr;
    AddonDefinition Definition{};
    std::unique_ptr<SoundEffects::App> Application;

    void AddonOptions()
    {
		if (Application) Application->RenderOptions();
    }
    void Render()
    {
        if (Application) Application->Render();
		if (Application) Application->Tick();
    }

    void OnAddonLoaded(void* aEventArgs)
    {
        int* signature = (int*)aEventArgs;

        if (!signature)
            return;

        if (*signature == RTAPI_SIG)
        {
            RTAPIData = (RTAPI::RealTimeData*)Api->DataLink.Get(DL_RTAPI);
        }
    }

    void OnAddonUnloaded(void* aEventArgs)
    {
        int* signature = (int*)aEventArgs;

        if (!signature) { return; }

        if (*signature == RTAPI_SIG)
        {
            RTAPIData = nullptr;
        }
    }

    void Unload()
    {
        Api->Renderer.Deregister(Render);
		Api->Renderer.Deregister(AddonOptions);
		Api->Events.Unsubscribe("EV_ADDON_LOADED", OnAddonLoaded);
		Api->Events.Unsubscribe("EV_ADDON_UNLOADED", OnAddonUnloaded);
        Application.reset();
        Api->Log(ELogLevel_INFO, "SoundEffects", "Sound Effects unloaded.");
        Api = nullptr;
    }

    void Load(AddonAPI* api)
    {
        Api = api;
        ImGui::SetCurrentContext(static_cast<ImGuiContext*>(Api->ImguiContext));
        ImGui::SetAllocatorFunctions(
            reinterpret_cast<void* (*)(size_t, void*)>(Api->ImguiMalloc),
            reinterpret_cast<void (*)(void*, void*)>(Api->ImguiFree));

        RTAPIData = (RTAPI::RealTimeData*)Api->DataLink.Get(DL_RTAPI);

        Application = std::make_unique<SoundEffects::App>(Api);
        Application->Initialize();

        Api->Renderer.Register(ERenderType_Render, Render);
		Api->Renderer.Register(ERenderType_OptionsRender, AddonOptions);
        Api->Events.Subscribe("EV_ADDON_LOADED", OnAddonLoaded);
        Api->Events.Subscribe("EV_ADDON_UNLOADED", OnAddonUnloaded);
        Api->Log(ELogLevel_INFO, "SoundEffects", "Sound Effects loaded.");
    }
}

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH) SelfModule = module;
    return TRUE;
}

extern "C" __declspec(dllexport) AddonDefinition* GetAddonDef()
{
    Definition.Signature = AddonSignature;
    Definition.APIVersion = NEXUS_API_VERSION;
    Definition.Name = "Sound Effects";
    Definition.Version = {2026, 10, 23, 1};
    Definition.Author = "Adler";
    Definition.Description = "根据玩家状态播放音效。Plays sound effect when character changes state";
    Definition.Load = Load;
    Definition.Unload = Unload;
    Definition.Flags = EAddonFlags_None;
    Definition.Provider = EUpdateProvider_GitHub;
    Definition.UpdateLink = "https://github.com/Adler4me/GW2_SoundEffects";
    return &Definition;
}
