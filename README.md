# GW2 Sound Effects

A Guild Wars 2 plugin based on the Nexus framework that plays custom sound effects when character states change.

基于 Nexus 框架的《激战2》插件，可在角色状态变化时播放自定义音效。

---

## What is it for / 用途

Plays custom audio files based on character states: **Death**, **Downed**, **Combat**, **Swimming**, **Underwater**, **Gliding**, and **Flying**.

根据角色状态（**死亡**、**倒地**、**战斗**、**游泳**、**水下**、**滑翔**、**飞行**）播放自定义音频文件。

---

## Installation / 安装步骤

### 1. Install Nexus / 安装 Nexus

Install the [Nexus](https://raidcore.gg/gw2/nexus) plugin manager.

安装 Nexus 插件管理器。推荐使用 [EzGame菲比整合包](https://ezgame.cc/guides/category/addons) 。

### 2. Install ArcDPS / 安装 ArcDPS

Install ArcDPS through the Nexus plugin library.

通过 Nexus 插件库安装 ArcDPS。如果已安装 EzGame菲比 整合包则跳过此步骤。

### 3. Install RealTimeAPI / 安装 RealTimeAPI

Download `rtapi.dll` from the [latest RealTimeAPI release](https://github.com/gwdevcommunity/GW2-RealTime-API-Releases/releases) and place it into the `Guild Wars 2\addons` folder. This repository only contains RTAPI's header files for compilation, not the DLL.

从 [RealTimeAPI 最新版](https://github.com/gwdevcommunity/GW2-RealTime-API-Releases/releases) 下载 `rtapi.dll`，放入 `Guild Wars 2\addons` 文件夹。本仓库只包含用于编译的 RTAPI 头文件，不提供 DLL。

### 4. Install And Enable SoundEffects / 安装和启动 SoundEffects

Place `SoundEffects.dll` into the `Guild Wars 2\addons` folder, then enable both RealTimeAPI and SoundEffects in Nexus.

将 `SoundEffects.dll` 放入 `Guild Wars 2\addons` 文件夹，然后在 Nexus 中启用 RealTimeAPI 和 SoundEffects。

## RealTimeAPI Compatibility / RealTimeAPI 兼容性说明

Nexus 会自动禁用没有针对最新游戏版本更新的 RealTimeAPI；此时在 Nexus 插件列表里**手动启用 RTAPI** 即可，本插件通常仍能正常工作。

We observed that after RealTimeAPI's 2026-11-21 release, the game updated on 2026-11-24 (build 210914, a minor fix) without RTAPI releasing a new build. Our addon still read all character states correctly, so RTAPI does not necessarily need an update for every game patch. If Nexus disables RTAPI after a game update, manually enable it in the Nexus addon list.

**注意：以上只经过少量验证（一次游戏更新后手动启用测试）。不保证每次游戏更新后角色状态数据都还能读取——如果某次更新后插件失效，请先查看 RealTimeAPI 是否已发布新版本。**

Note: this has only been verified a few times. There is no guarantee that character-state data stays readable after every game update. If the addon stops working after an update, check whether a new RealTimeAPI release is available.

## Screenshots / 截图

![English](screenshots/en.png)
![中文](screenshots/zh.png)

## Disclaimer / 声明

This project was primarily generated with the assistance of AI. The code may contain inaccuracies or suboptimal implementations. Use at your own discretion.

本项目大部分代码由 AI 辅助生成，可能存在不准确或非最优实现，请自行判断使用。
