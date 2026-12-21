[CmdletBinding()]
param([Parameter(Mandatory = $true)][string]$GamePath)
$ErrorActionPreference = 'Stop'
if (-not (Test-Path -LiteralPath (Join-Path $GamePath 'MonsterHunterWorld.exe'))) { throw 'MonsterHunterWorld.exe was not found in GamePath.' }
$gameRunning = [bool](Get-Process -Name MonsterHunterWorld -ErrorAction SilentlyContinue)
$sourceDirectory = $PSScriptRoot
if (-not (Test-Path -LiteralPath (Join-Path $sourceDirectory 'CameraFacingAttack.dll'))) { $sourceDirectory = Join-Path (Split-Path -Parent $PSScriptRoot) 'dist' }
$targetDirectory = Join-Path $GamePath 'nativePC\plugins'
New-Item -ItemType Directory -Force -Path $targetDirectory | Out-Null
$dllTarget = Join-Path $targetDirectory 'CameraFacingAttack.dll'
$backup = $null
if (Test-Path -LiteralPath $dllTarget) {
    $backup = "$dllTarget.backup-$(Get-Date -Format 'yyyyMMdd-HHmmss')"
    Move-Item -LiteralPath $dllTarget -Destination $backup
    Write-Output "Existing CameraFacingAttack.dll backed up to $backup"
}
try {
    Copy-Item -LiteralPath (Join-Path $sourceDirectory 'CameraFacingAttack.dll') -Destination $dllTarget -Force
} catch {
    if ($backup -and (Test-Path -LiteralPath $backup)) {
        Move-Item -LiteralPath $backup -Destination $dllTarget -Force
    }
    throw
}
$iniTarget = Join-Path $targetDirectory 'CameraFacingAttack.ini'
if (-not (Test-Path -LiteralPath $iniTarget)) { Copy-Item -LiteralPath (Join-Path $sourceDirectory 'CameraFacingAttack.ini') -Destination $iniTarget }
Write-Output "Installed CameraFacingAttack to $targetDirectory"
Write-Output 'Existing configuration and all other mods were preserved.'

if ($gameRunning) { Write-Output 'The running game keeps its existing DLL loaded. Restart the game to activate this update.' }
