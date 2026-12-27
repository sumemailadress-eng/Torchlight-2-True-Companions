# Installs True Companions. Close the game first. Run again to update. Uninstall.ps1 puts everything back.
param([string]$Game = "C:\Program Files (x86)\GOG Galaxy\Games\Torchlight 2", [string]$Docs = [Environment]::GetFolderPath('MyDocuments'), [string]$Desktop = [Environment]::GetFolderPath('Desktop'))
$ErrorActionPreference = 'Stop'; $here = $PSScriptRoot
if (-not (Test-Path "$Game\Torchlight2.exe")) { throw "Torchlight2.exe not found in $Game. Use -Game to give the right folder." }
if (Get-Process Torchlight2, ModLauncher -ErrorAction SilentlyContinue) { throw "Close Torchlight II and its mod launcher first." }
$mods = "$Docs\My Games\Runic Games\Torchlight 2\mods"; New-Item -ItemType Directory -Force $mods | Out-Null
Copy-Item "$here\TrueCompanions.MOD" $mods -Force
Copy-Item "$here\Plugin_Companions.dll" $Game -Force
if (-not (Test-Path "$Game\TrueCompanions.ini")) { Copy-Item "$here\TrueCompanions.ini" $Game }
else {                                                                # keep the player's settings and only add options that are new in this version
    $ini = "$Game\TrueCompanions.ini"; $s = [IO.File]::ReadAllText($ini); $new = [IO.File]::ReadAllText("$here\TrueCompanions.ini")
    $m = [regex]::Match($new, '(?s); open chests.*?Defeat=1\r?\n')
    if ($m.Success -and $s -notmatch '(?m)^\s*(OpenChests|Defeat)\s*=' -and $s -match '(?m)^\[Party\][ \t]*\r?\n') {
        $at = $s.IndexOf($Matches[0]) + $Matches[0].Length; [IO.File]::WriteAllText($ini, $s.Insert($at, $m.Value), (New-Object Text.UTF8Encoding($false)))
    }
}
$cfg = "$Game\Plugins.cfg"; $t = [IO.File]::ReadAllText($cfg)
if ($t -notmatch '(?m)^\s*Plugin=Plugin_Companions\s*$') {
    if (-not (Test-Path "$cfg.before-TrueCompanions")) { Copy-Item $cfg "$cfg.before-TrueCompanions" }
    $nl = if ($t.Contains("`r`n")) { "`r`n" } else { "`n" }; if (-not $t.EndsWith("`n")) { $t += $nl }
    [IO.File]::WriteAllText($cfg, $t + "Plugin=Plugin_Companions" + $nl, (New-Object Text.ASCIIEncoding))
}
# Desktop shortcut that starts the game with this mod on, the same way the mod launcher does (MODSCHEME=<list of mods>), without touching the launcher's own list.
$nl = "`r`n"; $guid = 0x5472756543000001                                                             # MOD_GUID in source/data/build_mod.py
[IO.File]::WriteAllText("$Docs\My Games\Runic Games\Torchlight 2\TrueCompanions.sch", "[MODS]$nl`t<INTEGER64>MODGUID:$guid$nl[/MODS]$nl", [Text.Encoding]::Unicode)
$s = (New-Object -ComObject WScript.Shell).CreateShortcut("$Desktop\Torchlight 2 - True Companions.lnk")
$s.TargetPath = "$Game\Torchlight2.exe"; $s.Arguments = 'MODSCHEME=TRUECOMPANIONS.SCH'; $s.WorkingDirectory = $Game
$s.IconLocation = "$Game\Torchlight2.exe,0"; $s.Description = 'Torchlight II with the True Companions mod'; $s.Save()
"Installed. Start the game with the desktop shortcut 'Torchlight 2 - True Companions', or through its mod launcher with 'True Companions' switched on."
