[CmdletBinding()]
param(
    [string]$Version,
    [string]$OutputDirectory = 'artifacts'
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$pluginSource = Get-Content -Raw -LiteralPath (Join-Path $root 'src\plugin.c')
$sourceVersion = [regex]::Match($pluginSource, '#define CFA_VERSION "([0-9]+\.[0-9]+\.[0-9]+)"').Groups[1].Value
if (-not $Version) { $Version = $sourceVersion }
if (-not $sourceVersion -or $Version -ne $sourceVersion) { throw 'Package version must match CFA_VERSION in src/plugin.c.' }
if (-not [IO.Path]::IsPathRooted($OutputDirectory)) { $OutputDirectory = Join-Path $root $OutputDirectory }
New-Item -ItemType Directory -Force -Path $OutputDirectory | Out-Null
$zipPath = Join-Path $OutputDirectory "MHW-CameraFacingAttack-v$Version.zip"
$hashPath = Join-Path $OutputDirectory "MHW-CameraFacingAttack-v$Version.sha256"
if ((Test-Path -LiteralPath $zipPath) -or (Test-Path -LiteralPath $hashPath)) {
    throw 'This version already has package files in OutputDirectory. Choose another output directory to rebuild it.'
}
$stage = Join-Path $root ("build\package-" + [guid]::NewGuid().ToString('N'))
$plugins = Join-Path $stage 'nativePC\plugins'
New-Item -ItemType Directory -Force -Path $plugins,(Join-Path $stage 'licenses'),(Join-Path $stage 'docs') | Out-Null
foreach ($name in @('CameraFacingAttack.dll','CameraFacingAttack.ini')) {
    Copy-Item -LiteralPath (Join-Path $root "dist\$name") -Destination (Join-Path $plugins $name)
}
foreach ($name in @('README.md','CHANGELOG.md','THIRD_PARTY_NOTICES.md')) {
    Copy-Item -LiteralPath (Join-Path $root $name) -Destination (Join-Path $stage $name)
}
Copy-Item -LiteralPath (Join-Path $root 'docs\DEVELOPMENT.md') -Destination (Join-Path $stage 'docs')
Copy-Item -LiteralPath (Join-Path $root 'licenses\MinHook-LICENSE.txt') -Destination (Join-Path $stage 'licenses')
Copy-Item -LiteralPath (Join-Path $root 'licenses\SharpPluginLoader-MIT.txt') -Destination (Join-Path $stage 'licenses')
$installText = @(
    "This package contains the Windows x64 Stracker's Loader plugin.",
    'Copy nativePC into the folder containing MonsterHunterWorld.exe.',
    'Keep an existing CameraFacingAttack.ini when updating if you want to preserve your settings.',
    'Restart the game after replacing the DLL. The default toggle key is F6.',
    'Read README.md for installation, configuration, compatibility and troubleshooting.'
)
$installText | Set-Content -Encoding utf8 -LiteralPath (Join-Path $stage 'INSTALL.txt')
Compress-Archive -Path (Join-Path $stage '*') -DestinationPath $zipPath -CompressionLevel Optimal
$hash = (Get-FileHash -LiteralPath $zipPath -Algorithm SHA256).Hash.ToLowerInvariant()
"$hash  $([IO.Path]::GetFileName($zipPath))" | Set-Content -Encoding ascii -LiteralPath $hashPath
Write-Output $zipPath
Write-Output $hashPath
