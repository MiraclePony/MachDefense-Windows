**English** · [简体中文](BUILD.md)

# Build on Windows

To play, [download the standalone EXE](https://github.com/MiraclePony/MachDefense-Windows/releases/latest/download/MachDefense.exe). The following instructions are for building from source on Windows x64.

## Requirements

1. Install Python 3.11 or newer. The scripts use the standard library. This release was built with Python 3.14.
2. Extract [LLVM-MinGW 20261215 UCRT x86_64](https://github.com/mstorsjo/llvm-mingw/releases/tag/20261215) to `llvm` in the repository root. Check that `llvm/bin/clang++.exe` exists.
3. Provide a copy of the WeMade iOS 1.0.3 package that you have permission to use. Check the [package identifier and SHA-256](../NOTICE.en.md). Other editions labeled 1.0.3 may differ. The repository excludes the original IPA.

Open PowerShell at the repository root. Adjust the local IPA path on the first line as needed.

~~~powershell
python prepare.py ".\MachDefense v1.0.3 - (com.wemadeent.HeavyMachDefence).ipa"
python build.py core host pack
Get-FileHash -LiteralPath .\MachDefense.exe -Algorithm SHA256
~~~

`prepare.py` checks the package and individual assets, then combines images, audio and map files with the tables and glyph atlases from `src/Resources` in the `assets` directory. The build packages the Windows host, game core, fonts and resources into `MachDefense.exe`. The host uses Win32, Direct3D 11 and XAudio2. Build timestamps can change the checksum.

Use a fresh directory for release builds to avoid stale object files. Keep IPAs, extracted assets, personal saves, test captures and toolchains out of commits.

## Tests

~~~powershell
python build.py tests CampaignTests GameSessionTests CoreContentTests NaturalCampaignTests
.\obj\GameSessionTests.exe assets
.\obj\CampaignTests.exe assets
.\obj\CoreContentTests.exe assets
.\obj\NaturalCampaignTests.exe assets
~~~

`CampaignTests` forces stage endings to check progression and saves across all 80 stages. `NaturalCampaignTests` uses reinforced units, increased durability and extra supplies to test automated combat. Neither test measures the difficulty of normal play.

Run `python build.py host qa` to build `QA.exe`. Run it in an empty folder. It uses software rendering, mutes output and creates temporary profiles, frame captures and `qa.log` in its working directory. Use a new folder for each run when testing the defaults and the [three optional flag combinations](OPTIONS.en.md). Keep the test executable and its output out of the release.

[Back to the project](../README.md)
