# Removes True Companions. Dismiss the companions in game first if they carry things you want (they drop them for you).
param([string]$Game = "C:\Program Files (x86)\GOG Galaxy\Games\Torchlight 2", [string]$Docs = [Environment]::GetFolderPath('MyDocuments'), [string]$Desktop = [Environment]::GetFolderPath('Desktop'))
$ErrorActionPreference = 'Stop'
if (Get-Process Torchlight2, ModLauncher -ErrorAction SilentlyContinue) { throw "Close Torchlight II and its mod launcher first." }
$cfg = "$Game\Plugins.cfg"; $t = [IO.File]::ReadAllText($cfg)
[IO.File]::WriteAllText($cfg, [regex]::Replace($t, '(?m)^[ \t]*Plugin=Plugin_Companions[^\n]*\n?', ''), (New-Object Text.ASCIIEncoding))      # the line goes first: the game will not start with the line but no file
foreach ($f in "$Game\Plugin_Companions.dll", "$Game\TrueCompanions.ini", "$cfg.before-TrueCompanions", "$Docs\My Games\Runic Games\Torchlight 2\mods\TrueCompanions.MOD", "$Docs\My Games\Runic Games\Torchlight 2\TrueCompanions.log", "$Docs\My Games\Runic Games\Torchlight 2\TrueCompanions.sch", "$Desktop\Torchlight 2 - True Companions.lnk") { if (Test-Path $f) { Remove-Item $f } }
"Removed."
