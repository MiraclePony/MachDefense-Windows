[English](OPTIONS.en.md) · **简体中文**

# 可选启动参数

平时双击 `MachDefense.exe` 即可按普通进度游玩。以下两个本地测试选项相互独立，**默认关闭**。没有联网开关，游戏也不会把开关状态写进存档或配置文件。

请先退出正在运行的游戏，再在 EXE 所在文件夹打开 PowerShell，按需要选择一行运行。参数区分大小写。

| 运行命令 | 本次启动的效果 |
| --- | --- |
| `.\MachDefense.exe` | 正常解锁进度，购买图标禁用 |
| `.\MachDefense.exe --stage-unlock` | 在选关界面显示「解锁全部关卡」按钮 |
| `.\MachDefense.exe --credit-shop` | 启用战斗界面的信用点领取入口 |
| `.\MachDefense.exe --stage-unlock --credit-shop` | 同时显示两个入口 |

## 对存档的影响

- **选关**　点击「解锁全部关卡」后，本次运行可选择全部 80 关。点击按钮本身不写存档，也不标记通关。实际打赢关卡等操作仍按游戏规则保存进度。
- **信用点**　点击战斗界面的 `$ → Cr` 图标进入离线领取界面。每次确认「免费领取」可获得 300,000 信用点，取消不改变余额。没有真实支付或联网交易。信用点写入当前指挥官的存档，关闭入口后余额仍会保留。
- **恢复默认**　退出后重新双击 EXE。若想保留一份完全未使用测试功能的进度，建议先新建一个测试指挥官，或在退出游戏后备份 `%LOCALAPPDATA%\MachDefenseWin` 目录。

## 维护接口

[win/host.hpp](../win/host.hpp) 的 `LocalOptions::read()` 只读取当前进程的命令行。[HostServices](../src/Sources/Core/Contracts/Game.hpp) 通过 `stageUnlockEnabled()` 与 `creditShopEnabled()` 提供两个功能开关，默认均返回 `false`。`openAllStages()` 与 `allStagesOpen()` 负责本次运行的选关状态。回归测试见 [win/qa.hpp](../win/qa.hpp)。

[返回下载与操作说明](../README.zh-CN.md)
