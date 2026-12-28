**English** · [简体中文](README.zh-CN.md)

# Heavy MACH: Defense for Windows

Remember sending out your first mech on the original iPad? This unofficial Windows port brings all 80 stages of the iOS game back for offline play. Hold the line with turrets, send your mechs up the battlefield and time a missile strike to break through the enemy base.

**[Download MachDefense.exe](https://github.com/MiraclePony/MachDefense-Windows/releases/latest/download/MachDefense.exe)**　·　[Release notes](https://github.com/MiraclePony/MachDefense-Windows/releases/latest)　·　[SHA-256 checksum](https://github.com/MiraclePony/MachDefense-Windows/releases/latest/download/SHA256SUMS.txt)

Windows 10 / 11 x64　·　English and Simplified Chinese　·　74 MiB　·　No installation required

<p align="center">
  <img src="docs/images/title-en.png" width="31%" alt="Heavy MACH: Defense title screen">
  <img src="docs/images/battle-en.png" width="31%" alt="A squad of mechs attacking the enemy base">
  <img src="docs/images/equipment-en.png" width="31%" alt="Upgrading a machine gun on the equipment screen">
</p>

## Start playing

1. Download and run **MachDefense.exe**. The EXE includes all game assets. You don't need an emulator, an IPA or the source code.
2. Click the title, choose **NEW** and name your commander. You can mix Chinese characters, English letters and numbers, up to 10 characters.
3. Click your save slot, pick the first mission on the [stage selection screen](docs/images/missions-en.png) and press **OK**.
4. Click a unit on the right to deploy it. Drag the battlefield or click the radar to move the camera. The missile icon opens special attacks. Use the tools button to change equipment.

Destroy enemy units and clear stages to earn credits. Stages unlock as you play. The purchase icon stays disabled and there are no real-money transactions. Both [optional launch settings](docs/OPTIONS.en.md) are off by default.

## Switch the game language

On first launch, the game uses **Simplified Chinese** if your Windows display language is Chinese. Otherwise it starts in **English**. During a battle, open **Menu** in the bottom-right corner and use the **Language** control above the volume sliders. The game remembers your choice.

## Controls

**Battles continue in the background, even when minimized.** Press Space before you switch away if you want to pause.

| Key | Action |
| --- | --- |
| Space | Pause or resume a battle |
| 1–7 | Select a unit slot, from top to bottom |
| F1 | Show controls and the save folder location |
| F2 | Switch between tablet and phone layouts |
| F8 | View software licenses |
| F9 | Mute or restore audio |
| F11 | Toggle fullscreen |

## Local saves

The download contains no player saves. A fresh installation starts with a new commander. If you have played the standard Windows port before, the game loads your existing progress.

Press `Win + R` and enter `%LOCALAPPDATA%\MachDefenseWin`. The folder contains `MachDefense.sav`, its backup `MachDefense.bak` and the language preference `language.ini`. To move your progress to another PC, close the game and copy the whole folder.

## Credits and rights

**Hae-jun Byun** created the original game, with artwork by **Jae-cheol Park**. This port uses Jun Young Jee’s [gelb2/MachDefense v0.3 core](https://github.com/gelb2/MachDefense/tree/45d91b9b7911aa7b38215237d74dd979b67b9760) and images, audio and maps from WeMade’s iOS 1.0.3 release. **CODEX** developed the Windows port and Simplified Chinese localization. **hornball** maintains the fan project.

> This free, unofficial fan port is for personal use and discussion. The original game and its assets belong to their respective creators and rights holders. Please delete the game build and its copies **within 24 hours of downloading**.

[Rights, sources and contact](NOTICE.en.md)　·　[Build from source](docs/BUILD.en.md)　·　[Report an issue](https://github.com/MiraclePony/MachDefense-Windows/issues)
