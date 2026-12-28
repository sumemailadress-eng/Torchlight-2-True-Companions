# True Companions for Torchlight II

Four AI companions who play alongside you like a party of real players. They follow you, fight, cast spells, scout the map, open chests, pick up loot, trade, wear better gear, help each other up and answer when you talk to them, all through an in-game chat window and party panel.

**Single player, Torchlight II 1.27 (GOG).** They do not use your pet slot, so your pet comes too.

- [The companions](#the-companions)
- [What they can do](#what-they-can-do)
- [Requirements](#requirements)
- [Install](#install)
- [Quick start](#quick-start)
- [Keys and party panel](#keys-and-party-panel)
- [Commands](#commands)
- [How things work in play](#how-things-work-in-play)
- [Settings](#settings)
- [Free conversation with a local AI (optional)](#free-conversation-with-a-local-ai-optional)
- [Limits and known issues](#limits-and-known-issues)
- [Troubleshooting](#troubleshooting)
- [Uninstall](#uninstall)
- [How it works](#how-it-works)
- [Building from source](#building-from-source)

## The companions

| Companion | Class | Starts with | Role |
|---|---|---|---|
| **Korrin** | Berserker | Claws | Charges in |
| **Lyra** | Embermage | Staff | Spells, heals the party |
| **Brandt** | Engineer | Two-handed hammer | Toughest of the four, protects the group |
| **Vessa** | Outlander | Bow | Fights at range |

They match your level and learn more skills as you level up. The number is the level at which each skill unlocks.

| Companion | Skills |
|---|---|
| **Korrin** | Eviscerate (1), Howl (3), Shadow Burst (5), Wolfstrike (9), Raze (14), Ravage (21), Battle Rage (28) |
| **Lyra** | Prismatic Bolt (1), group heal (1), Icy Blast (4), Firebombs (8), Frostbite (14), Shockbolts (21) |
| **Brandt** | Ember Hammer (1), Seismic Slam (4), Forcefield (6), Flame Hammer (8), Tremor (18) |
| **Vessa** | Glaive Throw (1), Cursed Daggers (5), Shattering Glaive (10), Venomous Hail (17) |

## What they can do

- **Follow** you, hold a position, or come back when called.
- **Explore on their own.** Scouts remember where they have been, spread out from each other and report when the area is done.
- **Fight** with weapons and class skills, and focus your target when asked.
- **Loot** by the rule you choose: nothing, gold and potions, magic items and better, or everything.
- **Open chests**, weapon racks, bone piles and similar containers.
- **Trade** through a window showing their bag and yours. They can also sell junk for you.
- **Equip upgrades** by themselves.
- **Fall and be rescued.** You and the other companions can help them up.
- **Talk.** Each has their own personality, with chat lines and speech bubbles. They understand ordinary sentences as orders.

## Requirements

- Windows
- Torchlight II **1.27**, GOG version. The plugin checks the game program first and stays inactive if it is a different build. Other stores and versions have not been tested.

You do not need to install anything else to play.

## Install

1. Download **TrueCompanions-1.1.2.zip** from the [latest release](https://github.com/sumemailadress-eng/Torchlight-2-True-Companions/releases/latest).
2. Unpack the whole ZIP file.
3. Close the game and its mod launcher.
4. Double-click **Install.bat**.
5. A window asks for your Torchlight 2 folder, the one with `Torchlight2.exe` in it. If the installer found the game, the folder is already selected. Press **OK**.

Windows may warn about a file from the internet, and asks for permission if the game folder is protected. The installer stops without changing anything if the game is not the GOG version 1.27.

To update, do the same with the newer version. It keeps your settings.

You can also run it from PowerShell and give the folder yourself:

```powershell
powershell -ExecutionPolicy Bypass -File .\Install.ps1 -Game "D:\Games\Torchlight 2"
```

<details>
<summary>What the installer changes</summary>

| Where | What |
|---|---|
| Game folder | Adds `Plugin_Companions.dll` and `TrueCompanions.ini` |
| Game folder | Adds the line `Plugin=Plugin_Companions` to `Plugins.cfg`, after saving the original as `Plugins.cfg.before-TrueCompanions` |
| `Documents\My Games\Runic Games\Torchlight 2\mods` | Adds `TrueCompanions.MOD` |
| `Documents\My Games\Runic Games\Torchlight 2` | Adds `TrueCompanions.sch`, the mod list used by the shortcut |
| Desktop | Adds the shortcut **Torchlight 2 - True Companions** |

It does not touch your saves, and no original game files are replaced.
</details>

## Quick start

1. Double-click **Torchlight 2 - True Companions** on the desktop. It starts the game with this mod only. To use other mods too, start `ModLauncher.exe` from the game folder and switch on **True Companions** there.
2. Load or create a character. The game keeps modded characters in a separate `modsave` folder, so use a new or copied one.
3. Once you are in the game world, press **T**, type `recruit all` and press **Enter**. Nothing happens on the title screen.
4. Try `follow me`, `explore and loot everything`, or `Vessa, hold here`.

## Keys and party panel

| Key | Action |
|---|---|
| **T** | Open the chat. Enter sends, Esc closes, Up repeats an earlier line |
| **K** | Show or hide the party panel |
| **G** | Everyone attacks your target |

You can change the keys in the [settings](#settings).

The panel shows each companion's health and what they are doing, with buttons for **Follow**, **Hold**, **Scout**, **Fight** and **Bag**. Below them is **Recruit all**, or once someone is with you, buttons for all follow, all attack and the loot rule.

## Commands

Talk normally. There are many ways to say each thing, and these are examples. Type `help` in game for a short list.

**Who you are talking to**

| Say | Who acts |
|---|---|
| `explore` | Everyone |
| `Vessa, explore` | Only Vessa |
| `everyone except Brandt hold here` | The other three |
| `Vessa, explore and loot everything` | Several orders in one sentence |

Class names and nicknames work too, such as `mage`, `tank` or `archer`.

**Party and movement**

| Say | What happens |
|---|---|
| `recruit all`, `recruit Lyra`, `join me` | They join you |
| `dismiss Korrin`, `Korrin, go home` | They leave, and drop what they carry for you. Needs a name |
| `follow me`, `with me`, `let's go` | They follow you |
| `hold here`, `stay`, `wait` | They guard that spot |
| `come here`, `regroup` | They return to you |
| `explore`, `scout ahead`, `clear the map` | They explore on their own |
| `where are you` | They tell you where they are |
| `status` | Level, health and weapon power |

**Combat**

| Say | What happens |
|---|---|
| `attack`, `kill it`, `focus` | They attack your target |
| `stop fighting`, `stand down` | They stop attacking |
| `fight`, `weapons free` | They fight freely again |
| `heal me` | Lyra heals you, if she is with you and ready |

**Loot and chests**

| Say | What happens |
|---|---|
| `loot everything` | Pick up all kinds of loot |
| `loot magic` | Magic items and better, gems, gold and potions |
| `loot gold` | Only gold and potions |
| `stop looting` | Pick up nothing |
| `loot now`, `grab that` | Pick up what is lying nearby |
| `open chests`, `leave the chests` | Switch chest opening on or off |

**Gear and trading**

| Say | What happens |
|---|---|
| `trade`, `show me your bag` | Opens the trade window |
| `give me your loot` | They hand over what they carry |
| `sell junk` | They sell ordinary and magic gear from their bags, and you get the gold |
| `equip`, `gear up` | They put on their best gear |

You can also say hello, thank them or ask for a joke.

## How things work in play

### Falling and rescue
At no health a companion collapses.
- **Help them up** by standing close for about three seconds. Other companions go and help too. They get up with half their health.
- **After a minute without help they are gone**, and everything they carried drops where they fell. You can recruit them again, but they start over with basic gear.
- **If you leave the area** while someone is down, they get back up.

For the gentler way, set `Defeat=0`: they fall back for ten seconds, then return and never lose anything.

### Weapons and damage
Damage grows with level, then is multiplied by how good their weapon is for that level: from 60% for an outdated weapon to 250% for one far above it. It is dealt in the weapon's own damage types. `status` shows this as weapon power. With `AutoEquip` on they choose weapons by damage.

### Chests
They open containers near you or on their way. Traps still go off. Locked chests, quest chests, doors and levers are left to you, and scouts call out locked chests.

### What they never do
- Pick up, sell or trade quest items.
- Sell uniques, legendaries, gems or spells with `sell junk`.

## Settings

Edit `TrueCompanions.ini` in the game folder, then restart the game.

| Section | Option | Default | Meaning |
|---|---|---|---|
| `[Keys]` | `Talk` | `T` | Opens the chat |
| | `Panel` | `K` | Shows or hides the party panel |
| | `Attack` | `G` | Everyone attacks your target |
| `[Party]` | `OpenChests` | `1` | Open chests and other containers by themselves |
| | `Defeat` | `1` | `1`: they can be lost if nobody helps. `0`: they always return |
| | `Loot` | `2` | `0` nothing, `1` gold and potions, `2` also magic items and better, `3` everything |
| | `AutoEquip` | `1` | Put on clearly better gear by themselves |
| | `OverheadSpeech` | `1` | Speech bubbles over their heads |
| | `Barks` | `1` | Small talk nobody asked for |
| | `AutoRecruit` | `0` | Call all four when a game starts |
| `[Interface]` | `ScalePercent` | `100` | Size of the chat and panel, 60 to 200 |
| `[LocalAI]` | `Enabled` | `0` | Free conversation, see below |
| | `Port` | `11434` | Ollama's port |
| | `Model` | `llama3.2` | Ollama model to use |

## Free conversation with a local AI (optional)

Without this, the companions understand orders and answer with written lines. To let them chat about anything:

1. Install [Ollama](https://ollama.com) on the same PC.
2. Get a model:

   ```powershell
   ollama pull llama3.2
   ```

3. Set `Enabled=1` under `[LocalAI]` in `TrueCompanions.ini`.

Orders are never sent to the model, only chat that is not an order. The plugin talks only to `127.0.0.1` and sends nothing to the internet.

## Limits and known issues

- **Single player only.** In multiplayer the companions switch themselves off. The game does not tell other players about companions made this way, or about changes to their health and gear, so each player's game would drift apart.
- **One game build only.** The plugin works with exact locations in the 1.27 program and does nothing on any other build.
- **Before removing the mod**, dismiss your companions so that they drop what they carry.

## Changes

**1.1.2**
- Companions who follow you no longer run a long way around a wall for loot or a chest on the other side. They give up when the way leads off, and stay within about 26 paces of you. Scouts sent to explore still go anywhere.
- New installer: double-click `Install.bat` and choose the game folder.

**1.1.1**
- Fixed the errors logged as `fault c0000005 at 005a5114 in tick`. A companion could reach for gold that had been picked up a moment earlier. They now check that an item is still on the ground first.
- Companions can no longer be recruited on the title screen. Before, they were lost when the game loaded and came back a few seconds later, and they could also join a different character.
- The log now shows the time, each new area and how many companions arrived.

**1.1**
- Companions open chests, can be knocked down and rescued, and hit as hard as their weapons.

## Troubleshooting

The log is `Documents\My Games\Runic Games\Torchlight 2\TrueCompanions.log`. It is written again each time the game starts, and every line has the time in front.

| Problem | What to try |
|---|---|
| **T** does nothing | It only works in the game world, not on the title screen. Otherwise check the log. `attached to Torchlight II 1.27` means the plugin loaded. No log means the plugin did not start: run `Install.bat` again |
| The log says the plugin stays inactive | Your game is a different build |
| `recruit all` brings nobody | The mod itself is not switched on. Use the desktop shortcut, or switch on True Companions in the mod launcher |
| My character is missing | Modded characters are saved separately, in `modsave` |
| Companions stop responding | The plugin switches itself off after repeated errors so that the game can carry on. Restart the game and check the log |

When reporting a problem, include the log and what you were doing at the time.

## Uninstall

Dismiss your companions by name in game first, close the game, then double-click **Uninstall.bat**. It finds the game folder by itself, or asks if it cannot.

It removes everything the installer added, including your `TrueCompanions.ini`, and takes the added line out of `Plugins.cfg`.

## How it works

The mod has two parts.

**`TrueCompanions.MOD`** is an ordinary Torchlight II mod. It adds the four companions as units with player looks, and 22 skills based on the game's own class skills, adjusted for companions.

**`Plugin_Companions.dll`** is the brain. Torchlight II uses the Ogre graphics engine, which loads the plugins listed in `Plugins.cfg`, so no game program is modified on disk. At start the plugin:

1. Compares 39 pieces of the game's code with what it expects, and stays inactive if any differ.
2. Hooks the update step of the player and of monsters. Everything that is not a companion goes straight to the game's own code.
3. Uses the game's own functions for walking, skills, items and trading, and draws its chat and panel with the game's interface library, CEGUI.

Errors inside the plugin are caught and logged. After more than eight it switches itself off and the game carries on.

### Files

| Path | What it is |
|---|---|
| `Install.bat`, `Install.ps1` | Installer |
| `Uninstall.bat`, `Uninstall.ps1` | Uninstaller |
| `GameFolder.ps1` | Finds the game folder and asks for it, for both |
| `TrueCompanions.MOD` | Built data mod |
| `Plugin_Companions.dll` | Built plugin, 32-bit |
| `TrueCompanions.ini` | Default settings |
| `source/data/build_mod.py` | Builds the data mod |
| `source/data/tl2fmt.py` | Reads and writes Torchlight II's file formats |
| `source/plugin/brain.h` | Understanding orders, exploration memory, personalities, loot rules |
| `source/plugin/ai.cpp` | Following, fighting, scouting, looting, chests, rescue, gear |
| `source/plugin/ui.cpp` | Chat, party panel, trade window, speech bubbles |
| `source/plugin/engine.*`, `signatures.h` | Connection to the game |
| `source/plugin/llm.cpp` | Optional Ollama chat |
| `source/plugin/main.cpp` | Start-up, settings, hooks and error handling |
| `source/tests/` | Offline tests that never start the game |
| `source/tools_make_signatures.py` | Regenerates `signatures.h` from the game program |

## Building from source

**Plugin.** Needs Visual Studio 2019 or 2022 (Build Tools are enough) with the C++ workload. This writes `source\Plugin_Companions.dll`:

```powershell
.\source\build_plugin.bat
```

**Data mod.** Needs Python 3 and a folder holding `MEDIA` extracted from your own copy of the game's `DATA.PAK`. The game's files are not included here.

```powershell
python source\data\build_mod.py C:\path\to\extracted TrueCompanions.MOD
```

**Tests.** The test bench runs the real plugin code against a small stand-in for the game: a maze with monsters, loot and chests.

```powershell
.\source\build_tests.bat
```

```powershell
.\source\tests\obj\test_words.exe
```

The simulator takes the game program, an existing folder for its output and a seed:

```powershell
.\source\tests\obj\sim.exe "C:\Program Files (x86)\GOG Galaxy\Games\Torchlight 2\Torchlight2.exe" . 1
```

Add `exe` at the end to check only that the plugin matches your copy of the game.

## Credits

Made with [Claude Code](https://claude.com/claude-code).

This is an unofficial fan project, not affiliated with or endorsed by Runic Games or the owners of Torchlight. Torchlight II and its content belong to their owners. You need your own copy of the game.
