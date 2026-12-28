# Installs True Companions (Install.bat starts this). Asks for the game folder unless -Game gives it. Run again to update. Uninstall puts everything back.
param([string]$Game, [string]$Docs = [Environment]::GetFolderPath('MyDocuments'), [string]$Desktop = [Environment]::GetFolderPath('Desktop'), [switch]$Elevated)
$ErrorActionPreference = 'Stop'; $here = $PSScriptRoot; . "$here\GameFolder.ps1"
trap { Stop-WithMessage $_ $Elevated }
if (-not $Game) { $Game = Read-GameFolder (Find-GameFolder $Desktop) }; $Game = $Game.TrimEnd('\')
if (-not (Test-Path -LiteralPath "$Game\Torchlight2.exe")) { throw "Torchlight2.exe is not in $Game. Nothing was changed." }
if (-not (Test-GameBuild $Game)) { throw "This is not the GOG version 1.27 of Torchlight II that the mod is made for, so it would not work. Nothing was changed." }
if (Get-Process Torchlight2, ModLauncher -ErrorAction SilentlyContinue) { throw "Close Torchlight II and its mod launcher first, then run this again." }
if (-not (Test-CanWrite $Game)) { if ($Elevated) { throw "Windows does not allow changes in $Game." }; Invoke-Elevated "$here\Install.ps1" $Game $Docs $Desktop; "Installed in $Game. Start the game with the desktop shortcut 'Torchlight 2 - True Companions'."; exit 0 }
$mods = "$Docs\My Games\Runic Games\Torchlight 2\mods"; New-Item -ItemType Directory -Force $mods | Out-Null
Copy-Item -LiteralPath "$here\TrueCompanions.MOD" $mods -Force
Copy-Item -LiteralPath "$here\Plugin_Companions.dll" $Game -Force
if (-not (Test-Path -LiteralPath "$Game\TrueCompanions.ini")) { Copy-Item -LiteralPath "$here\TrueCompanions.ini" $Game }
else {                                                                # keep the player's settings and only add options that are new in this version
    $ini = "$Game\TrueCompanions.ini"; $s = [IO.File]::ReadAllText($ini); $new = [IO.File]::ReadAllText("$here\TrueCompanions.ini")
    $m = [regex]::Match($new, '(?s); open chests.*?Defeat=1\r?\n')
    if ($m.Success -and $s -notmatch '(?m)^\s*(OpenChests|Defeat)\s*=' -and $s -match '(?m)^\[Party\][ \t]*\r?\n') {
        $at = $s.IndexOf($Matches[0]) + $Matches[0].Length; [IO.File]::WriteAllText($ini, $s.Insert($at, $m.Value), (New-Object Text.UTF8Encoding($false)))
    }
}
$cfg = "$Game\Plugins.cfg"; $t = [IO.File]::ReadAllText($cfg)
if ($t -notmatch '(?m)^\s*Plugin=Plugin_Companions\s*$') {
    if (-not (Test-Path -LiteralPath "$cfg.before-TrueCompanions")) { Copy-Item -LiteralPath $cfg "$cfg.before-TrueCompanions" }
    $nl = if ($t.Contains("`r`n")) { "`r`n" } else { "`n" }; if (-not $t.EndsWith("`n")) { $t += $nl }
    [IO.File]::WriteAllText($cfg, $t + "Plugin=Plugin_Companions" + $nl, (New-Object Text.ASCIIEncoding))
}
# Desktop shortcut that starts the game with this mod on, the same way the mod launcher does (MODSCHEME=<list of mods>), without touching the launcher's own list.
$nl = "`r`n"; $guid = 0x5472756543000001                                                             # MOD_GUID in source/data/build_mod.py
[IO.File]::WriteAllText("$Docs\My Games\Runic Games\Torchlight 2\TrueCompanions.sch", "[MODS]$nl`t<INTEGER64>MODGUID:$guid$nl[/MODS]$nl", [Text.Encoding]::Unicode)
$s = (New-Object -ComObject WScript.Shell).CreateShortcut("$Desktop\Torchlight 2 - True Companions.lnk")
$s.TargetPath = "$Game\Torchlight2.exe"; $s.Arguments = 'MODSCHEME=TRUECOMPANIONS.SCH'; $s.WorkingDirectory = $Game
$s.IconLocation = "$Game\Torchlight2.exe,0"; $s.Description = 'Torchlight II with the True Companions mod'; $s.Save()
"Installed in $Game. Start the game with the desktop shortcut 'Torchlight 2 - True Companions', or through its mod launcher with 'True Companions' switched on."
