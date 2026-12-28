# Removes True Companions. Dismiss the companions in game first if they carry things you want (they drop them for you).
param([string]$Game, [string]$Docs = [Environment]::GetFolderPath('MyDocuments'), [string]$Desktop = [Environment]::GetFolderPath('Desktop'), [switch]$Elevated)
$ErrorActionPreference = 'Stop'; . "$PSScriptRoot\GameFolder.ps1"
trap { Stop-WithMessage $_ $Elevated }
if (-not $Game) { $Game = Find-GameFolder $Desktop; if (-not $Game -or -not (Test-Path -LiteralPath "$Game\Plugin_Companions.dll")) { $Game = Read-GameFolder $Game } }; $Game = $Game.TrimEnd('\')
if (-not (Test-Path -LiteralPath "$Game\Plugins.cfg")) { throw "Plugins.cfg is not in $Game. Nothing was changed." }
if (Get-Process Torchlight2, ModLauncher -ErrorAction SilentlyContinue) { throw "Close Torchlight II and its mod launcher first, then run this again." }
if (-not (Test-CanWrite $Game)) { if ($Elevated) { throw "Windows does not allow changes in $Game." }; Invoke-Elevated "$PSScriptRoot\Uninstall.ps1" $Game $Docs $Desktop; "Removed from $Game."; exit 0 }
$cfg = "$Game\Plugins.cfg"; $t = [IO.File]::ReadAllText($cfg)
[IO.File]::WriteAllText($cfg, [regex]::Replace($t, '(?m)^[ \t]*Plugin=Plugin_Companions[^\n]*\n?', ''), (New-Object Text.ASCIIEncoding))      # the line goes first: the game will not start with the line but no file
foreach ($f in "$Game\Plugin_Companions.dll", "$Game\TrueCompanions.ini", "$cfg.before-TrueCompanions", "$Docs\My Games\Runic Games\Torchlight 2\mods\TrueCompanions.MOD", "$Docs\My Games\Runic Games\Torchlight 2\TrueCompanions.log", "$Docs\My Games\Runic Games\Torchlight 2\TrueCompanions.sch", "$Desktop\Torchlight 2 - True Companions.lnk") { if (Test-Path -LiteralPath $f) { Remove-Item -LiteralPath $f } }
"Removed from $Game."
