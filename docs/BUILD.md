# 在 Windows 上构建

只想玩游戏请[下载单文件 EXE](https://github.com/MiraclePony/MachDefense-Windows/releases/latest/download/MachDefense-CN.exe)。以下步骤供开发者在 Windows x64 上使用。

## 环境与输入

1. 安装 Python 3.11 或更高版本，脚本只用标准库。此版本使用 Python 3.14。
2. 将 [LLVM-MinGW 20261215 UCRT x86_64](https://github.com/mstorsjo/llvm-mingw/releases/tag/20261215) 解压到仓库根目录下的 `llvm`，确认 `llvm/bin/clang++.exe` 存在。
3. 准备你有权使用的 WeMade iOS 1.0.3 安装包。见[包名与 SHA-256](../NOTICE.md)。其他发行方的 1.0.3 可能不匹配。原始 IPA 不随仓库分发。

在仓库根目录打开 PowerShell。第一行的参数可改为安装包的实际路径。

~~~powershell
python prepare.py ".\MachDefense v1.0.3 - (com.wemadeent.HeavyMachDefence).ipa"
python build.py core host pack
Copy-Item -LiteralPath .\MachDefense.exe -Destination .\MachDefense-CN.exe
Get-FileHash -LiteralPath .\MachDefense-CN.exe -Algorithm SHA256
~~~

`prepare.py` 检查本地 IPA 整体及素材匹配情况，将图像、音频和地图文件与 `src/Resources` 的表格和字形图集合并到 `assets`。构建程序将 Windows 原生代码、游戏核心、字体与资源打包到同一个 EXE。Windows 平台层使用 Win32、Direct3D 11 和 XAudio2。构建时间等因素可能导致文件校验值变化。

建议在新目录中进行正式构建，避免复用旧目标文件。请勿提交本地 IPA、解包目录、测试截图、个人存档或工具链。

## 验证

~~~powershell
python build.py tests CampaignTests GameSessionTests CoreContentTests NaturalCampaignTests
.\obj\GameSessionTests.exe assets
.\obj\CampaignTests.exe assets
.\obj\CoreContentTests.exe assets
.\obj\NaturalCampaignTests.exe assets
~~~

`CampaignTests` 强制触发结算，检查 80 关之间的存档与进度衔接。`NaturalCampaignTests` 使用强化队伍、耐久和补给检查自动战斗。这些测试均无法评估普通难度下的实际通关体验。

运行 `python build.py host qa` 可以额外构建 `QA.exe`。请将它放进独立空目录再运行。它会在工作目录内生成临时测试档案、画面帧与 `qa.log`，使用软件渲染并关闭外放。分别使用默认启动和[三种可选启动组合](OPTIONS.md)时，每次使用新目录。请勿把测试程序或其输出放进发行包。

[返回项目首页](../README.md)
