**English** · [简体中文](OPTIONS.md)

# Optional launch settings

Double-click `MachDefense.exe` to play with normal progression. The two local testing options below are independent and **off by default**. They apply only to the current process. The game does not store the switches in your save or settings.

Exit the game first. Open PowerShell in the folder containing the EXE and run one of these commands. The flags are case-sensitive.

| Command | What changes for this session |
| --- | --- |
| `.\MachDefense.exe` | Normal progression and a disabled purchase icon |
| `.\MachDefense.exe --stage-unlock` | Shows **Unlock All Stages** on the stage selection screen |
| `.\MachDefense.exe --credit-shop` | Enables the offline credit claim screen during battle |
| `.\MachDefense.exe --stage-unlock --credit-shop` | Enables both options |

## What happens to your save

- **Stage access**　Click **Unlock All Stages** to select any of the 80 stages during this run. Clicking the button leaves the save and your completion record untouched. Winning a battle still saves your progress.
- **Credits**　Click the `$ → Cr` icon during a battle. Each click on **Claim Free** adds 300,000 credits to the active commander’s save. Canceling leaves the balance unchanged. There is no payment or network transaction. Credits you claim remain available after you restart.
- **Return to normal play**　Exit and double-click the EXE. To keep your main save separate, use a test commander or back up `%LOCALAPPDATA%\MachDefenseWin` with the game closed.

## Implementation

`LocalOptions::read()` in [win/host.hpp](../win/host.hpp) reads the process command line. [HostServices](../src/Sources/Core/Contracts/Game.hpp) exposes `stageUnlockEnabled()` and `creditShopEnabled()`. Both default to `false`. The methods `openAllStages()` and `allStagesOpen()` manage stage access for the current run. See [win/qa.hpp](../win/qa.hpp) for regression tests.

[Back to downloads and controls](../README.md)
