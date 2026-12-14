# RobCo Arcade - Terminal Hacking Overhaul

An xNVSE plugin for Fallout: New Vegas. Find a game hidden in a terminal's junk characters, beat it to unlock the terminal, or stick with the classic password puzzle.

**[Download RobCo Arcade 1.0.0 for Windows](https://github.com/rizenmusic/RobcoArcade/releases/download/v1.0.0/RobCoArcade-1.0.0.zip)** · [Release notes](https://github.com/rizenmusic/RobcoArcade/releases/tag/v1.0.0) · [Build from source](#build-from-source)

> At initial publication, Nexus Mods had quarantined the upload for review. The reason was unconfirmed. The release archive contains a native DLL. Source code, build instructions and checksums are available below for independent review.

## What's in a terminal?

By default, one in four terminals offers an arcade game. Select its animated token to preview the rules and controls. **PLAY** spends the token. Win and the terminal unlocks. Lose and you return to the password puzzle with your remaining attempts intact.

| Game | Objective |
| --- | --- |
| Pong | Beat the terminal in a paddle duel. |
| Decrypt | Dodge the firewall's attacks until decryption finishes. |
| Sector Zero | Clear three waves of drones and defeat one of six bosses. |
| Lucky 21 | Beat the dealer using a limited supply of scans and burns. |
| Feral Horde | Survive waves of feral ghouls. Luck influences your starting gear. |
| HELIOS Circuit | Route power through the grid before it overheats. |
| V.A.T.S. Bankshot | Clear three rooms with a limited number of ricochets. |

All seven games support mouse and keyboard or a gamepad. Press **P** or **Back / View** to open the arcade pause menu.

In classic hacking, rejected words and junk characters fade into the background. Science highlights bonus brackets. Intelligence and Luck can reveal smileys, exploits and a slot machine. Couriers with Wild Wasteland may encounter a few surprises. The arcade games are available without the trait.

## Installation

Requires Fallout: New Vegas **1.4.0.525** and [xNVSE](https://github.com/xNVSE/NVSE/releases/tag/6.4.9) **6.4.9** (the version used for this build).

1. Download **RobCoArcade-1.0.0.zip** from the release assets. GitHub's automatic source archives are for developers.
2. Install the ZIP with your mod manager, or merge its `Data` folder into the game directory with the game closed.
3. Launch the game with xNVSE. No ESP or ESM is required.

```text
Data/
├── NVSE/Plugins/
│   ├── RobCoArcade.dll
│   └── RobCoArcade.ini
└── Menus/RobCoArcade/
    └── takeover.xml
```

**Upgrading from Science Terminal Hints?** Disable the old plugin before enabling RobCo Arcade. Copy any custom settings into `RobCoArcade.ini`. Loading both DLLs at once can cause conflicts.

To uninstall, close the game and disable the mod in your manager or remove the three files above.

## Configuration

Edit [RobCoArcade.ini](RobCoArcade.ini) in `Data\NVSE\Plugins`. The file documents each option. Settings under `[Arcade]` reload on the next hacking board.

| Section | Setting | Effect |
| --- | --- | --- |
| `[Features]` | `bArcadeGames=0` | Disable all arcade games while keeping the other features. |
| `[Arcade]` | `iChancePercent=50` | Offer a game on 50% of terminals. The default is 25%. |
| `[Arcade]` | `bArcadeChanceEqualsScience=1` | Use your current Science skill as the percentage chance. |
| `[Arcade]` | `bDirectLaunch=1` | Open the rules screen immediately on eligible terminals. |
| `[Arcade]` | `sArcadeWeights=0,0,1,1,1,1,1` | Disable Pong and Decrypt. Weights follow the order in the table above. |

## Build from source

1. Install Visual Studio 2022 or its Build Tools with **Desktop development with C++**, the MSVC x86/x64 tools and a Windows SDK.
2. Download the [xNVSE 6.4.9 source tree](https://github.com/xNVSE/NVSE/archive/refs/tags/6.4.9.zip) and extract it. The SDK root must contain `nvse\nvse\PluginAPI.h`.
3. Download and extract the [v1.0.0 source](https://github.com/rizenmusic/RobcoArcade/archive/refs/tags/v1.0.0.zip). Open Command Prompt in the directory containing [Build.cmd](Build.cmd).
4. Run the following command with your SDK path.

```bat
Build.cmd "C:\path\to\NVSE-6.4.9"
```

The script selects the x86 toolchain, builds the plugin, copies the INI and XML, and runs the standalone test suite. The three distributable files appear under `build\Data`. The test executable stays outside that folder. In-game testing requires a separate Fallout: New Vegas installation.

## Release verification

[RobCoArcade.cpp](RobCoArcade.cpp) contains the xNVSE entry points. [Hooks.cpp](src/Hooks.cpp) handles terminal menu callbacks, [Input.cpp](src/Input.cpp) handles arcade controls, and [takeover.xml](menus/takeover.xml) defines the UI layer used by the arcade and screen effects. The plugin leaves `hacking_menu.xml` unchanged.

SHA-256 hashes for the published v1.0.0 files

```text
66fdca6ae3bd8df1791f9847bc26bd104af16eee247ad0d3eb3a9956579bcd44  RobCoArcade-1.0.0.zip
cdf061505a45c431ec8abe26047ce21c02996bce43a9ff76d31ac39d7faf8536  RobCoArcade.dll
```

To verify the download in PowerShell, run `Get-FileHash .\RobCoArcade-1.0.0.zip -Algorithm SHA256`. A local rebuild can have a different hash because the linker records build timestamps.
