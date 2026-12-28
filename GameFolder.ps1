# Shared by Install.ps1 and Uninstall.ps1: finds the game folder and asks the player to confirm it.
$GameStamp = 1796975309; $GameSize = 0x43d9000                               # EXE_STAMP and EXE_IMAGESIZE in source/plugin/signatures.h: GOG 1.27
function Find-GameFolder([string]$Desktop) {                          # likely places, best first: the shortcut of an earlier install, GOG's own record, the usual folder
    $found = @()
    $lnk = "$Desktop\Torchlight 2 - True Companions.lnk"
    if (Test-Path -LiteralPath $lnk) { $t = (New-Object -ComObject WScript.Shell).CreateShortcut($lnk).TargetPath; if ($t) { $found += Split-Path $t } }
    foreach ($k in 'HKLM:\SOFTWARE\WOW6432Node\GOG.com\Games\*', 'HKLM:\SOFTWARE\GOG.com\Games\*') {
        $found += Get-ItemProperty $k -ErrorAction SilentlyContinue | Where-Object { $_.gameName -like 'Torchlight II*' } | ForEach-Object { $_.path } }
    $found += "${env:ProgramFiles(x86)}\GOG Galaxy\Games\Torchlight 2", 'C:\GOG Games\Torchlight 2', 'C:\GOG Games\Torchlight II'
    foreach ($f in $found) { if ($f -and (Test-Path -LiteralPath "$f\Torchlight2.exe")) { return $f.TrimEnd('\') } }
}
function Read-GameFolder([string]$Suggest) {
    Add-Type -AssemblyName System.Windows.Forms; $top = New-Object Windows.Forms.Form -Property @{ TopMost = $true }
    $d = New-Object Windows.Forms.FolderBrowserDialog; $d.ShowNewFolderButton = $false; $d.SelectedPath = $Suggest
    $d.Description = "Choose your Torchlight 2 game folder (the one with Torchlight2.exe in it)." + $(if ($Suggest) { "`nFound: $Suggest" })
    while ($true) {
        if ($d.ShowDialog($top) -ne 'OK') { throw 'Cancelled. Nothing was changed.' }
        if (Test-Path -LiteralPath "$($d.SelectedPath)\Torchlight2.exe") { return $d.SelectedPath.TrimEnd('\') }
        if ([Windows.Forms.MessageBox]::Show($top, "Torchlight2.exe is not in this folder:`n$($d.SelectedPath)`n`nChoose another one?", 'True Companions', 'OKCancel', 'Warning') -ne 'OK') { throw 'Cancelled. Nothing was changed.' }
    }
}
function Test-GameBuild([string]$Game) {                              # the same test the plugin makes: link time and image size of Torchlight2.exe
    $f = [IO.File]::OpenRead("$Game\Torchlight2.exe"); $r = New-Object IO.BinaryReader $f
    try { $f.Position = 0x3c; $pe = $r.ReadUInt32(); $f.Position = $pe + 8; $stamp = $r.ReadUInt32(); $f.Position = $pe + 0x50; $stamp -eq $GameStamp -and $r.ReadUInt32() -eq $GameSize } catch { $false } finally { $f.Close() }
}
function Test-CanWrite([string]$Folder) { $p = "$Folder\tc_write_test.tmp"; try { [IO.File]::WriteAllText($p, ''); [IO.File]::Delete($p); $true } catch { $false } }
function Invoke-Elevated([string]$Script, [string]$Game, [string]$Docs, [string]$Desktop) {      # hands over the folders of the player who started this: the administrator may be someone else
    "Windows needs your permission to change files in $Game."
    $a = '-NoProfile -ExecutionPolicy Bypass -File "{0}" -Game "{1}" -Docs "{2}" -Desktop "{3}" -Elevated' -f $Script, $Game, $Docs.TrimEnd('\'), $Desktop.TrimEnd('\')
    try { $p = Start-Process "$PSHOME\powershell.exe" $a -Verb RunAs -Wait -PassThru } catch { throw 'Permission was not given. Nothing was changed.' }
    if ($p.ExitCode) { throw 'It did not finish. The other window said why.' }
}
function Stop-WithMessage($Problem, [bool]$Wait) { Write-Host "$Problem" -ForegroundColor Red; if ($Wait) { Read-Host 'Press Enter to close' | Out-Null }; exit 1 }
