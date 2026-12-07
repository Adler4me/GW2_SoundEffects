# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project

A Guild Wars 2 addon built on the Nexus plugin framework. It watches character states via RealTimeAPI and plays a random user-bound audio file when a state changes: Dead, Downed, Combat, Swimming, Underwater, Gliding, Flying.

Output is a single x64 DLL (`bin/<Config>/SoundEffects.dll`) that users drop into `Guild Wars 2\addons` alongside `rtapi.dll`.

## Build

There are no tests, linters, or package managers. Vendored dependencies are compiled directly into the DLL.

```bash
# Release (C++20)
"D:/VisualStudio/MSBuild/Current/Bin/MSBuild.exe" SoundEffects.sln -p:Configuration=Release -p:Platform=x64 -m

# Debug (C++17, /MDd-style MultiThreadedDebug)
"D:/VisualStudio/MSBuild/Current/Bin/MSBuild.exe" SoundEffects.sln -p:Configuration=Debug -p:Platform=x64 -m
```

The project uses toolset `v145` under VS 18 and `v143` otherwise (see `SoundEffects.vcxproj`). If MSBuild is not at that path, locate it with `vswhere.exe -latest -find "MSBuild/**/Bin/MSBuild.exe"`.

## Architecture

`src/entry.cpp` is the DLL boundary: `GetAddonDef()` returns the Nexus addon definition with `Load`/`Unload`, and registers two renderer callbacks.

- `ERenderType_Render` → `App::Render()` + `App::Tick()`. Called every frame.
- `ERenderType_OptionsRender` → `App::RenderOptions()`. Called only while the Nexus options panel is open.

`App` owns `Settings`, `AudioManager`, `CharacterState`, and `PreviousState`. `Tick()` is the only place state transitions are detected: it compares each `CharacterState` flag against `PreviousState`, plays on a false→true edge, then copies current into previous. Death is checked before downed because instant deaths set both flags.

`RTAPIData` (a global from `Globals.cpp`) is filled by the `EV_ADDON_LOADED`/`EV_ADDON_UNLOADED` event subscriptions; `RTAPIData->GameState` must be `Gameplay` before any state is read.

### Bindings and audio

- `Settings` holds, per `SoundEvent`, an ordered list of up to `MaxFilesPerEvent` (5) paths, plus one shared `enabled` flag and one shared `volume`.
- `AudioManager` mirrors that with `unordered_map<SoundEvent, vector<unique_ptr<Sound>>>`. **The vector index is the binding index** — `Load()` always appends a slot, even when decoding fails, so settings indices and sound indices never drift. Any code that inserts, removes, or reloads sounds must preserve this lockstep.
- `PlayRandom()` picks uniformly at random and is a no-op if any file for that event is still playing (prevents voice stacking on fast toggling states).
- `Play(event, index)` is the UI preview path: it stops everything for that event first, then plays the chosen file.
- `ma_sound` must never move after `ma_sound_init_from_file` — the engine holds pointers into it, which is why sounds are held by `unique_ptr` rather than by value in a `vector`.

### Settings persistence

`Settings.json` lives in the addon directory. Schema per event is `{"Files": [...], "Volume": int, "Enabled": bool}`. The loader also accepts the legacy single-file schema `{"Name", "Path", "Volume", "Enabled"}` and converts `Path` into a one-element `Files` list on the next save. Missing files are pruned at startup and the cleaned list is saved.

### File picker

`FileDialog` runs the multi-select `GetOpenFileNameW` on a worker thread so the game's render loop never blocks. `BeginOpenAudioFiles()` starts it; `App::PollFileDialog()` (called from `Render()`) applies results on the UI thread. The dialog is owned by the window titled `Guild Wars 2` (falling back to the foreground window). Parsing of the NUL-packed multi-select buffer is in `ParseMultiSelectBuffer`.

## UI conventions

The UI is bilingual and picks the language at runtime: `App::FontLoaded` sets `isChineseUI` by probing the font for a CJK glyph. **Every user-facing string must be provided in both languages** via `isChineseUI ? L"中文" : "English"` ternaries, and Chinese labels need the loaded CJK font, which is why rendering is wrapped in `FontScope`.

The vendored ImGui is 1.80 with some later APIs removed — `BeginDisabled`/`EndDisabled` do not exist. Dim and gate manually instead (see the Add button in `App::DrawSoundBind`).

## Release

`Definition.Version` in `src/entry.cpp` is the addon version shown by Nexus; bump it for user-visible changes.
