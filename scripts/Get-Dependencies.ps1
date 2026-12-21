[CmdletBinding()]
param([string]$ArchivePath)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$toolsDirectory = Join-Path $root 'tools'
$compiler = Join-Path $toolsDirectory 'zig-x86_64-windows-0.14.1\zig.exe'
$expectedHash = '554F5378228923FFD558EAC35E21AF020C73789D87AFEABF4BFD16F2E6FEED2C'
$minhook = Join-Path $root 'third_party\minhook-1.3.4\include\MinHook.h'
if (-not (Test-Path -LiteralPath $minhook)) {
    throw 'The vendored MinHook sources are missing. Clone or extract the complete repository.'
}
if (-not (Test-Path -LiteralPath $compiler)) {
    New-Item -ItemType Directory -Force -Path $toolsDirectory | Out-Null
    if ($ArchivePath) {
        $archive = (Resolve-Path -LiteralPath $ArchivePath).Path
    } else {
        $archive = Join-Path $toolsDirectory 'zig-0.14.1.zip'
        if (-not (Test-Path -LiteralPath $archive)) {
            Write-Output 'Downloading Zig 0.14.1 from ziglang.org.'
            Invoke-WebRequest -Uri 'https://ziglang.org/download/0.14.1/zig-x86_64-windows-0.14.1.zip' -OutFile $archive
        }
    }
    $actualHash = (Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash
    if ($actualHash -ne $expectedHash) {
        throw 'The Zig archive SHA-256 does not match the official 0.14.1 Windows x64 release. Nothing was extracted.'
    }
    Expand-Archive -LiteralPath $archive -DestinationPath $toolsDirectory -Force
}
$version = & $compiler version
if ($LASTEXITCODE -ne 0 -or $version.Trim() -ne '0.14.1') { throw 'Expected Zig version 0.14.1.' }
Write-Output "Ready. Zig $version and MinHook 1.3.4."
