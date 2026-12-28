# Heavy MACH: Defense · 重装机甲：防御战

还记得在初代 iPad 上攒够能量、派出第一台机甲的那一刻吗？这款早期 iOS 横向攻防游戏现在可以在 Windows 上离线玩了。守住基地，搭配炮塔和机甲，选准时机呼叫特殊攻击，一路打到第 80 关。

**[下载 Windows 单文件版 · MachDefense-CN.exe](https://github.com/MiraclePony/MachDefense-Windows/releases/latest/download/MachDefense-CN.exe)**　·　[版本说明](https://github.com/MiraclePony/MachDefense-Windows/releases/latest)　·　[SHA-256 校验文件](https://github.com/MiraclePony/MachDefense-Windows/releases/latest/download/SHA256SUMS.txt)

Windows 10 / 11 x64　·　简体中文 / English　·　约 74 MiB　·　免安装

> 本作是免费、非官方的粉丝移植，仅供个人体验与交流。原作版权归原作者及相应权利人所有。请在下载后 **24 小时内自行删除** 含原作素材的发行包及其副本，支持正版。[查看版权与使用说明](NOTICE.md)

<p align="center">
  <img src="docs/images/title.png" width="31%" alt="Heavy MACH: Defense 标题画面">
  <img src="docs/images/battle.png" width="31%" alt="机甲与基地攻防实机画面">
  <img src="docs/images/equipment.png" width="31%" alt="机甲装备与升级界面">
</p>

## 开始游戏

1. 下载上面的 **MachDefense-CN.exe**，双击运行。游戏素材已打包，无需额外下载 IPA、模拟器或源码。
2. 点击标题，选择「新建」，给指挥官取一个 1 至 10 字的名字。支持中文、英文字母和数字。
3. 点击存档，进入[选关画面](docs/images/missions.png)，选中第一关并按「确定」。点击右侧单位出兵，拖动战场或点击雷达移动视角。
4. 击毁敌人、完成关卡可获得信用点。点工具按钮更换装备，点导弹图标使用特殊攻击。

首次启动跟随 Windows 显示语言，中文系统默认简体中文，其他系统默认英文。在战斗右下角的「菜单 / Menu」中，音量设置上方可以切换语言。手动选择会保留到下次启动。

**切换窗口或最小化时战斗仍会继续。** 离开前按空格暂停。

| 按键 | 操作 |
| --- | --- |
| 空格 | 暂停或继续战斗 |
| 1–7 | 依次选择右侧出战栏的单位 |
| F1 | 查看操作说明和存档位置 |
| F2 | 切换平板与手机画幅 |
| F8 | 查看许可信息 |
| F9 | 静音或恢复声音 |
| F11 | 切换全屏与窗口 |

## 进度与离线功能

- 默认按正常进度解锁关卡。信用点购买图标保留灰色禁用状态，游戏没有真实支付。开发与测试用的[可选启动参数](docs/OPTIONS.md)默认全部关闭。
- 发行包不带任何玩家存档。在新电脑上从新建指挥官开始。如果本机已有本项目普通版存档，游戏会继续读取。
- 按 `Win + R`，输入 `%LOCALAPPDATA%\MachDefenseWin` 即可打开存档目录。主存档是 `MachDefense.sav`，备份是 `MachDefense.bak`，语言偏好是 `language.ini`。迁移时请先退出游戏，再备份整个目录。

## 制作与来源

原作开发 **Hae-jun Byun**，美术 **Jae-cheol Park**。本版采用 Jun Young Jee 的 [gelb2/MachDefense v0.3 游戏核心](https://github.com/gelb2/MachDefense/tree/45d91b9b7911aa7b38215237d74dd979b67b9760)，原版图像、音频及地图文件来自 WeMade 发行的 iOS 1.0.3 安装包。Windows 移植与中文适配由 **CODEX** 制作，粉丝维护由 **hornball** 负责。

[版权、素材来源与联系渠道](NOTICE.md)　·　[从源码构建](docs/BUILD.md)　·　[反馈问题](https://github.com/MiraclePony/MachDefense-Windows/issues)

## English

[Download the standalone Windows x64 game](https://github.com/MiraclePony/MachDefense-Windows/releases/latest/download/MachDefense-CN.exe). The same EXE includes English and Simplified Chinese. Click the title, choose **NEW**, name your commander and pick a stage. Switch languages in **Menu** above the volume controls. Press **Space** to pause before switching away, even when minimized. **F1** opens the controls.

This free unofficial fan port is for personal evaluation and discussion. Original game rights remain with the respective creators and rights holders. Please delete the game build and its copies within 24 hours of downloading. See the [rights and credits notice](NOTICE.md).
